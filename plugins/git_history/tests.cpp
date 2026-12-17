#include "git_history.h"

#include <git2.h>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <stdexcept>
#include <string_view>

namespace {

using namespace git_history;
namespace fs = std::filesystem;

template<class T, void (*Free)(T*)>
using GitPtr = std::unique_ptr<T, decltype(Free)>;

void require(bool condition, std::string_view message) {
    if (!condition) throw std::runtime_error(std::string(message));
}

void check(int result) {
    if (result >= 0) return;
    const auto* error = git_error_last();
    throw std::runtime_error(error && error->message ? error->message : "libgit2 error");
}

struct GitRuntime {
    GitRuntime() { check(git_libgit2_init()); }
    ~GitRuntime() { git_libgit2_shutdown(); }
};

class TempDir {
public:
    TempDir() {
        const auto base = fs::temp_directory_path();
        std::random_device random;
        for (int i = 0; i < 10; ++i) {
            path = base / ("freeide-git-history-test-" + std::to_string(random()));
            if (fs::create_directory(path)) return;
        }
        throw std::runtime_error("Cannot create a temporary test directory");
    }

    ~TempDir() {
        std::error_code error;
        fs::remove_all(path, error);
    }

    fs::path path;
};

std::string to_hex(const git_oid& id) {
    char text[GIT_OID_MAX_HEXSIZE + 1]{};
    return git_oid_tostr(text, sizeof(text), &id);
}

GitPtr<git_repository, git_repository_free> init_repo(const fs::path& path, bool bare) {
    git_repository_init_options options{};
    check(git_repository_init_options_init(&options, GIT_REPOSITORY_INIT_OPTIONS_VERSION));
    options.flags = GIT_REPOSITORY_INIT_MKPATH;
    if (bare) options.flags |= GIT_REPOSITORY_INIT_BARE;
    options.initial_head = "main";
    git_repository* raw = nullptr;
    const auto utf8 = path.u8string();
    check(git_repository_init_ext(&raw, reinterpret_cast<const char*>(utf8.c_str()), &options));
    return {raw, git_repository_free};
}

class Fixture {
public:
    explicit Fixture(const fs::path& path, bool bare = false) : repo_(init_repo(path, bare)) {
        git_treebuilder* raw_builder = nullptr;
        check(git_treebuilder_new(&raw_builder, repo_.get(), nullptr));
        const GitPtr<git_treebuilder, git_treebuilder_free> builder(raw_builder, git_treebuilder_free);
        git_oid tree_id{};
        check(git_treebuilder_write(&tree_id, builder.get()));
        git_tree* raw_tree = nullptr;
        check(git_tree_lookup(&raw_tree, repo_.get(), &tree_id));
        tree_.reset(raw_tree);
    }

    struct File {
        const char* path;
        std::string_view content;
        git_filemode_t mode = GIT_FILEMODE_BLOB;
    };

    void files(std::initializer_list<File> files) {
        git_index* raw_index = nullptr;
        check(git_index_new(&raw_index));
        const GitPtr<git_index, git_index_free> index(raw_index, git_index_free);
        for (const auto& file : files) {
            git_index_entry entry{};
            entry.path = file.path;
            entry.mode = file.mode;
            check(git_blob_create_from_buffer(&entry.id, repo_.get(), file.content.data(), file.content.size()));
            check(git_index_add(index.get(), &entry));
        }
        git_oid id{};
        check(git_index_write_tree_to(&id, index.get(), repo_.get()));
        git_tree* raw = nullptr;
        check(git_tree_lookup(&raw, repo_.get(), &id));
        tree_.reset(raw);
    }

    git_oid commit(const char* message, git_time_t time, const std::vector<git_oid>& parents = {}) {
        std::vector<GitPtr<git_commit, git_commit_free>> owned_parents;
        std::vector<const git_commit*> parent_ptrs;
        for (const auto& parent : parents) {
            git_commit* raw = nullptr;
            check(git_commit_lookup(&raw, repo_.get(), &parent));
            owned_parents.emplace_back(raw, git_commit_free);
            parent_ptrs.push_back(raw);
        }
        git_signature* raw_author = nullptr;
        check(git_signature_new(&raw_author, "History Author", "author@example.test", time - 10, 330));
        const GitPtr<git_signature, git_signature_free> author(raw_author, git_signature_free);
        git_signature* raw_committer = nullptr;
        check(git_signature_new(&raw_committer, "History Committer", "committer@example.test", time, 0));
        const GitPtr<git_signature, git_signature_free> committer(raw_committer, git_signature_free);
        git_oid id{};
        check(git_commit_create(&id, repo_.get(), nullptr, author.get(), committer.get(), nullptr,
                                message, tree_.get(), parent_ptrs.size(), parent_ptrs.data()));
        return id;
    }

    void reference(const char* name, const git_oid& id) {
        git_reference* raw = nullptr;
        check(git_reference_create(&raw, repo_.get(), name, &id, 0, nullptr));
        git_reference_free(raw);
    }

    void symbolic(const char* name, const char* target) {
        git_reference* raw = nullptr;
        check(git_reference_symbolic_create(&raw, repo_.get(), name, target, 0, nullptr));
        git_reference_free(raw);
    }

    void pack_refs() {
        git_refdb* raw = nullptr;
        check(git_repository_refdb(&raw, repo_.get()));
        const GitPtr<git_refdb, git_refdb_free> refdb(raw, git_refdb_free);
        check(git_refdb_compress(refdb.get()));
    }

    void detach(const git_oid& id) { check(git_repository_set_head_detached(repo_.get(), &id)); }

    void pack_commits(const fs::path& pack_directory, const std::vector<git_oid>& commits) {
        git_packbuilder* raw = nullptr;
        check(git_packbuilder_new(&raw, repo_.get()));
        const GitPtr<git_packbuilder, git_packbuilder_free> pack(raw, git_packbuilder_free);
        for (const auto& id : commits) check(git_packbuilder_insert_commit(pack.get(), &id));
        const auto utf8 = pack_directory.u8string();
        check(git_packbuilder_write(pack.get(), reinterpret_cast<const char*>(utf8.c_str()), 0, nullptr, nullptr));
    }

private:
    GitPtr<git_repository, git_repository_free> repo_;
    GitPtr<git_tree, git_tree_free> tree_{nullptr, git_tree_free};
};

bool has_ref(const Row& row, std::string_view name, RefKind kind) {
    return std::any_of(row.refs.begin(), row.refs.end(), [&](const Ref& ref) {
        return ref.kind == kind && ref.name == name;
    });
}

std::size_t row_index(const History& history, const git_oid& id) {
    const auto hex = to_hex(id);
    const auto it = std::find_if(history.rows.begin(), history.rows.end(), [&](const Row& row) {
        return row.id == hex;
    });
    require(it != history.rows.end(), "A reachable commit was omitted");
    return static_cast<std::size_t>(it - history.rows.begin());
}

// Follow each Parent edge through Pass edges into exactly the parent commit.
void verify_graph(const History& history, const std::map<std::string, std::set<std::string>>& expected) {
    using Lanes = std::map<std::size_t, std::set<std::string>>;
    Lanes pending;
    std::map<std::string, std::set<std::string>> resolved;
    for (const auto& row : history.rows) {
        require(row.lane < history.lane_count, "Row lane is outside graph width");
        Lanes next;
        std::set<std::size_t> consumed;
        for (const auto& edge : row.edges) {
            require(edge.from_lane < history.lane_count && edge.to_lane < history.lane_count,
                    "Edge lane is outside graph width");
            switch (edge.kind) {
            case EdgeKind::Pass:
                require(edge.from_lane == edge.to_lane && edge.from_lane != row.lane,
                        "Pass edge did not stay in its lane");
                require(consumed.insert(edge.from_lane).second, "Multiple outgoing edges from the top of a lane");
                next[edge.to_lane].merge(pending.at(edge.from_lane));
                break;
            case EdgeKind::Incoming:
                require(edge.from_lane == row.lane && edge.to_lane == row.lane && edge.color == row.color,
                        "Incoming edge did not meet the row's commit and color");
                require(consumed.insert(edge.from_lane).second, "Multiple incoming edges for a node");
                for (const auto& child : pending.at(edge.from_lane)) resolved[child].insert(row.id);
                break;
            case EdgeKind::Parent:
                require(edge.from_lane == row.lane, "Parent edge did not start at the commit");
                next[edge.to_lane].insert(row.id);
                break;
            }
        }
        require(consumed.size() == pending.size(), "Pending lane left dangling across a row");
        pending = std::move(next);
    }
    require(pending.empty(), "A full history did not end all lanes");
    require(resolved == expected, "Graph edges connected the wrong commits");
}

void test_history(const fs::path& path) {
    Fixture fixture(path);
    const auto root = fixture.commit("Root", 700); // Its clock is ahead of all children.
    const auto left = fixture.commit("Local parent", 500, {root});
    const auto right = fixture.commit("Remote parent", 400, {root});
    const auto remote_only = fixture.commit("Remote-only tip", 450, {root});
    const auto merge = fixture.commit("Merge branches\n\nA full message.\n", 600, {left, right});
    const auto detached = fixture.commit("Reachable only when detached", 100);
    fixture.reference("refs/heads/main", merge);
    fixture.reference("refs/heads/local", left);
    fixture.reference("refs/remotes/origin/topic", right);
    fixture.reference("refs/remotes/upstream/main", remote_only);
    fixture.symbolic("refs/remotes/origin/HEAD", "refs/remotes/origin/topic");
    fixture.symbolic("refs/remotes/stale/HEAD", "refs/remotes/stale/missing");
    fixture.pack_refs();

    const auto nested = path / "src" / "nested";
    fs::create_directories(nested);
    require(!load(nested).error.empty(), "Selecting a subdirectory must not open a parent repository");
    const auto history = load(path);
    require(history.error.empty(), history.error);
    require(history.rows.size() == 5 && !history.truncated && history.empty_reason.empty(),
            "Expected all commits from HEAD, local branches and remote-tracking branches");
    require(history.head_branch == "main", "Symbolic HEAD did not expose its branch name");
    require(history.lane_count >= 2, "Merge requires a second graph lane");
    require(history.rows.front().id == to_hex(merge) && history.rows.back().id == to_hex(root),
            "Expected topological order despite a newer parent timestamp");

    const auto& merge_row = history.rows.front();
    require(merge_row.summary == "Merge branches" && merge_row.message == "Merge branches\n\nA full message.\n",
            "Commit summary or message is incorrect");
    require(merge_row.author == "History Author" && merge_row.author_email == "author@example.test" &&
            merge_row.author_time == 590 && merge_row.author_offset_minutes == 330,
            "Expected the author identity, timestamp and offset");
    require(has_ref(merge_row, "HEAD", RefKind::Head) && has_ref(merge_row, "main", RefKind::Local),
            "Expected HEAD and main on the merge");
    const auto& left_row = history.rows[row_index(history, left)];
    const auto& right_row = history.rows[row_index(history, right)];
    const auto& remote_row = history.rows[row_index(history, remote_only)];
    require(has_ref(left_row, "local", RefKind::Local), "Local branch label missing");
    require(has_ref(right_row, "origin/topic", RefKind::Remote) && has_ref(right_row, "origin/HEAD", RefKind::Remote),
            "Remote-tracking and symbolic remote labels missing");
    require(has_ref(remote_row, "upstream/main", RefKind::Remote), "Remote-only branch label missing");
    require(left_row.color == merge_row.color && right_row.color != merge_row.color,
            "Merge lanes did not retain distinct colors");
    verify_graph(history, {{to_hex(merge), {to_hex(left), to_hex(right)}},
                           {to_hex(left), {to_hex(root)}}, {to_hex(right), {to_hex(root)}},
                           {to_hex(remote_only), {to_hex(root)}}});

    const auto bounded = load(path / ".git", 2);
    require(bounded.error.empty(), bounded.error);
    require(bounded.rows.size() == 2 && bounded.truncated && bounded.rows[1].id == history.rows[1].id,
            "The limit should retain the same history prefix and mark truncation");
    const auto exact = load(path, 5);
    require(exact.rows.size() == 5 && !exact.truncated, "A full exact-size history is not truncated");
    const auto zero = load(path, 0);
    require(zero.rows.empty() && zero.truncated && !zero.empty_reason.empty(), "Zero limit should return no rows");

    fixture.detach(detached);
    const auto detached_history = load(path);
    require(detached_history.error.empty(), detached_history.error);
    require(detached_history.rows.size() == 6 && detached_history.head_branch.empty(),
            "Detached history should contain HEAD and all branch commits");
    const auto& detached_row = detached_history.rows[row_index(detached_history, detached)];
    require(has_ref(detached_row, "HEAD", RefKind::Head), "Detached HEAD label missing");
}

void test_bare_and_shallow(const fs::path& path) {
    Fixture fixture(path, true);
    const auto empty = load(path);
    require(empty.error.empty(), empty.error);
    require(empty.rows.empty() && !empty.empty_reason.empty() && empty.head_branch == "main",
            "An unborn bare repository should return a useful empty state");

    const auto root = fixture.commit("Original root", 100);
    const auto cutoff = fixture.commit("Shallow boundary", 200, {root});
    const auto head = fixture.commit("Bare HEAD", 300, {cutoff});
    fixture.reference("refs/heads/main", head);
    {
        std::ofstream shallow(path / "shallow");
        shallow << to_hex(cutoff) << '\n';
        require(shallow.good(), "Cannot write the shallow boundary fixture");
    }

    const auto history = load(path);
    require(history.error.empty(), history.error);
    require(history.rows.size() == 2 && !history.truncated, "A shallow bare repository should stop at its boundary");
    verify_graph(history, {{to_hex(head), {to_hex(cutoff)}}});
}

void test_packed_bare(const fs::path& source, const fs::path& staged) {
    Fixture fixture(source);
    const auto root = fixture.commit("Packed root", 100);
    const auto head = fixture.commit("Packed HEAD", 200, {root});
    fixture.reference("refs/heads/main", head);
    fixture.pack_refs();

    const auto repo = init_repo(staged, true);
    const auto pack_directory = staged / "objects" / "pack";
    fs::create_directories(pack_directory);
    fixture.pack_commits(pack_directory, {head, root});
    fs::copy_file(source / ".git" / "packed-refs", staged / "packed-refs");

    const auto history = load(staged);
    require(history.error.empty(), history.error);
    require(history.rows.size() == 2 && history.rows.front().id == to_hex(head),
            "Bare repository should read packed refs and packed objects");
    verify_graph(history, {{to_hex(head), {to_hex(root)}}});
}

void test_display_limits(const fs::path& path) {
    Fixture fixture(path, true);
    std::vector<git_oid> parents;
    for (int i = 0; i < 40; ++i) {
        const auto message = "Octopus parent " + std::to_string(i);
        parents.push_back(fixture.commit(message.c_str(), 100 + i));
    }
    const auto detached = fixture.commit("Separate history", 180);
    std::string message = "Legacy \xff and valid \xf0\x9f\x90\x99\n\n";
    message.append(20'000, 'a');
    const auto merge = fixture.commit(message.c_str(), 200, parents);
    fixture.reference("refs/heads/main", merge);
    fixture.reference("refs/heads/separate", detached);

    const auto history = load(path);
    require(history.error.empty(), history.error);
    require(history.rows.size() == 42 && !history.truncated && history.graph_truncated && history.lane_count <= 32,
            "Limit graph width while keeping reachable commits");
    const auto& row = history.rows.front();
    require(row.summary == "Legacy \xef\xbf\xbd and valid \xf0\x9f\x90\x99",
            "Replace invalid UTF-8 and preserve valid code points");
    require(row.message.size() <= 16 * 1024 && row.message.ends_with("\xe2\x80\xa6"),
            "Long commit message should end with a truncation marker");
}

void test_file_history(const fs::path& path) {
    Fixture fixture(path);
    constexpr auto file = "src/文件[1].txt";
    const auto unborn = load_file(path, file);
    require(unborn.error.empty() && unborn.rows.empty() && !unborn.empty_reason.empty(), "Unborn file history");
    fixture.files({{file, "one"}, {"other/文件[1].txt", "other"}});
    const auto added = fixture.commit("Add", 100);
    fixture.files({{file, "one"}, {"src/文件1.txt", "sibling"}});
    const auto unrelated = fixture.commit("Other files only", 200, {added});
    fixture.files({{file, "two"}});
    const auto modified = fixture.commit("Modify", 300, {unrelated});
    fixture.files({{file, "two", GIT_FILEMODE_BLOB_EXECUTABLE}});
    const auto mode = fixture.commit("Change mode only", 400, {modified});
    fixture.files({{"src/new.txt", "two", GIT_FILEMODE_BLOB_EXECUTABLE}});
    const auto moved = fixture.commit("Rename", 500, {mode});
    fixture.files({{"src/new.txt", "three"}});
    const auto tip = fixture.commit("Change new name", 600, {moved});
    fixture.reference("refs/heads/main", tip);
    fixture.reference("refs/remotes/origin/previous", mode);

    const auto history = load_file(path, file);
    require(history.error.empty(), history.error);
    require(history.rows.size() == 4 && history.rows[0].id == to_hex(moved) &&
            history.rows[1].id == to_hex(mode) && history.rows[2].id == to_hex(modified) &&
            history.rows[3].id == to_hex(added), "Fixed-path history must include deletion, mode, edit and add");
    require(history.head_branch == "main" && !has_ref(history.rows[0], "HEAD", RefKind::Head) &&
            has_ref(history.rows[1], "origin/previous", RefKind::Remote), "Do not move refs to filtered rows");
    require(history.lane_count == 1 && !history.graph_truncated, "Filtered history should have one lane");
    verify_graph(history, {});
    const auto renamed = load_file(path, "src/new.txt");
    require(renamed.rows.size() == 2 && renamed.rows.back().id == to_hex(moved), "Do not follow renames");
    const auto bounded = load_file(path / ".git", file, 2);
    require(bounded.rows.size() == 2 && bounded.truncated && bounded.rows.front().id == to_hex(moved),
            "Only matching commits count towards the limit");
    require(!load_file(path, file, 4).truncated, "An exact limit does not truncate");
    const auto zero = load_file(path, file, 0);
    require(zero.rows.empty() && zero.truncated && !zero.empty_reason.empty(), "Zero file history limit");
    for (const auto* name : {"src", "SRC/文件[1].txt", "src/*.txt", "missing.txt"}) {
        const auto missing = load_file(path, name);
        require(missing.error.empty() && missing.rows.empty() && !missing.truncated && !missing.empty_reason.empty(),
                "Directories, globs and case variants must not match");
    }
    for (const auto* name : {"", ".", "..", "a//b", "a/./b", "a/../b", "/abs", "C:/file", "C:file", "a/", "a\\b",
                             "\xc0\xaf", "a/\xf0\x90", "\xed\xa0\x80"}) {
        require(!load_file(path, name).error.empty(), "Invalid path was accepted");
    }
    require(!load_file(path, std::string_view("a\0b", 3)).error.empty(), "Embedded NUL truncated the path");
    require(load(path).rows.size() == 6, "A file query must not affect full history");
}

void test_file_merges(const fs::path& path) {
    Fixture fixture(path, true);
    const auto root = fixture.commit("Empty", 100);
    fixture.files({{"a", "left"}});
    const auto left = fixture.commit("Add left", 200, {root});
    fixture.files({{"a", "right"}});
    const auto right = fixture.commit("Add right", 300, {root});
    fixture.files({{"a", "left"}});
    const auto merge = fixture.commit("Keep first parent", 400, {left, right});
    const auto same = fixture.commit("Same on both sides", 500, {merge, left});
    fixture.files({});
    const auto deleted = fixture.commit("Delete", 600, {same});
    fixture.reference("refs/heads/main", deleted);
    fixture.files({{"a", "remote only"}});
    const auto remote = fixture.commit("Remote only", 700, {root});
    fixture.reference("refs/remotes/origin/other", remote);

    const auto history = load_file(path, "a");
    require(history.error.empty(), history.error);
    require(history.rows.size() == 5, "Skip empty root and merges with identical path state in all parents");
    for (const auto& id : {left, right, merge, deleted, remote}) (void)row_index(history, id);
    verify_graph(history, {});
}

} // namespace

int main() {
    try {
        const TempDir temp;
        require(!load({}).error.empty(), "Missing path should report an error");
        require(!load(temp.path / "missing").error.empty(), "Nonexistent path should report an error");
        require(!load(temp.path).error.empty(), "Nonrepository directory should report an error");

        const GitRuntime git;
        test_history(temp.path / fs::path(u8"history-路径"));
        test_file_history(temp.path / "files");
        test_file_merges(temp.path / "merges.git");
        test_bare_and_shallow(temp.path / "shallow.git");
        test_packed_bare(temp.path / "pack-source", temp.path / "packed.git");
        test_display_limits(temp.path / "octopus.git");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
