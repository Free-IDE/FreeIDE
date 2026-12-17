#include "git_history.h"

#include <git2.h>

#include <algorithm>
#include <memory>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace git_history {
namespace {

template<class T, void (*Free)(T*)>
using GitPtr = std::unique_ptr<T, decltype(Free)>;

struct GitRuntime {
    int status = git_libgit2_init();

    ~GitRuntime() {
        if (status >= 0) git_libgit2_shutdown();
    }
};

History failure(std::string message) {
    History history;
    history.error = std::move(message);
    return history;
}

// Returns zero for an invalid scalar or a truncated sequence. A continuation
// check stops on NUL, so no byte past the string terminator is inspected.
std::size_t utf8_unit(const char* text) {
    const auto lead = static_cast<unsigned char>(*text);
    if (lead < 0x80) return 1;
    if (lead < 0xc2 || lead > 0xf4) return 0;
    const std::size_t size = lead <= 0xdf ? 2 : lead <= 0xef ? 3 : 4;
    for (std::size_t i = 1; i < size; ++i) {
        const auto next = static_cast<unsigned char>(text[i]);
        if (next < 0x80 || next > 0xbf || (i == 1 && (
                (lead == 0xe0 && next < 0xa0) || (lead == 0xed && next > 0x9f) ||
                (lead == 0xf0 && next < 0x90) || (lead == 0xf4 && next > 0x8f)))) {
            return 0;
        }
    }
    return size;
}

// Git permits legacy encodings and malformed byte sequences in metadata.
// Keep display text bounded and replace invalid UTF-8 without splitting code points.
std::string display_text(const char* text, std::size_t max_bytes) {
    constexpr std::string_view replacement = "\xef\xbf\xbd";
    constexpr std::string_view ellipsis = "\xe2\x80\xa6";
    std::string result;
    if (!text) return result;
    std::size_t ellipsis_at = 0;
    while (*text) {
        const auto size = utf8_unit(text);
        const std::string_view unit = size ? std::string_view(text, size) : replacement;
        if (result.size() + unit.size() > max_bytes) {
            result.resize(ellipsis_at);
            result += ellipsis;
            break;
        }
        result += unit;
        if (result.size() + ellipsis.size() <= max_bytes) ellipsis_at = result.size();
        text += size ? size : 1;
    }
    return result;
}

History git_failure(std::string message) {
    if (const auto* error = git_error_last(); error && error->message && *error->message) {
        message += ": ";
        message += display_text(error->message, 2048);
    }
    return failure(std::move(message));
}

std::string oid_string(const git_oid* id) {
    char hex[GIT_OID_MAX_HEXSIZE + 1]{};
    return git_oid_tostr(hex, sizeof(hex), id);
}

class Graph {
public:
    void append(Row& row, const git_commit* commit) {
        const auto incoming = find_lane(row.id);
        unsigned int active = 0;
        for (std::size_t lane = 0; lane < lanes_.size(); ++lane) {
            if (lanes_[lane] && lane != incoming) {
                row.edges.push_back({lane, lane, lanes_[lane]->color, EdgeKind::Pass});
                ++active;
            }
        }

        if (incoming) {
            row.lane = *incoming;
            row.color = lanes_[*incoming]->color;
            row.edges.push_back({row.lane, row.lane, row.color, EdgeKind::Incoming});
            lanes_[*incoming].reset();
        } else {
            row.lane = free_lane();
            row.color = free_color();
        }
        width_ = std::max(width_, row.lane + 1);

        // Keep existing lane coordinates fixed, even when another lane terminates.
        // Continue the first parent in the node's lane unless it already has one.
        const auto parent_count = git_commit_parentcount(commit);
        if (parent_count > max_lanes) truncated_ = true;
        std::vector<std::size_t> drawn_parents;
        for (unsigned int i = 0; i < std::min(parent_count, max_lanes); ++i) {
            auto parent = oid_string(git_commit_parent_id(commit, i));
            auto target = find_lane(parent);
            if (!target) {
                target = i == 0 ? row.lane : free_lane();
                // Leave one display lane available for a disconnected commit.
                if (active >= max_lanes - 1 || *target >= max_lanes) {
                    truncated_ = true;
                    continue;
                }
                const auto color = i == 0 ? row.color : free_color(row.color);
                if (*target == lanes_.size()) lanes_.emplace_back();
                lanes_[*target] = Lane{std::move(parent), color};
                ++active;
            }
            // A hand-built commit can repeat the same parent OID.
            if (std::find(drawn_parents.begin(), drawn_parents.end(), *target) == drawn_parents.end()) {
                row.edges.push_back({row.lane, *target, lanes_[*target]->color, EdgeKind::Parent});
                drawn_parents.push_back(*target);
            }
        }

        width_ = std::max(width_, lanes_.size());
        while (!lanes_.empty() && !lanes_.back()) lanes_.pop_back();
    }

    std::size_t width() const { return width_; }
    bool truncated() const { return truncated_; }

private:
    static constexpr unsigned int max_lanes = 32;

    struct Lane {
        std::string target;
        std::size_t color;
    };

    std::optional<std::size_t> find_lane(std::string_view id) const {
        for (std::size_t i = 0; i < lanes_.size(); ++i) {
            if (lanes_[i] && lanes_[i]->target == id) return i;
        }
        return std::nullopt;
    }

    std::size_t free_lane() const {
        const auto it = std::find(lanes_.begin(), lanes_.end(), std::nullopt);
        return static_cast<std::size_t>(it - lanes_.begin());
    }

    std::size_t free_color(std::optional<std::size_t> reserved = std::nullopt) const {
        for (std::size_t color = 0;; ++color) {
            if (color == reserved) continue;
            const auto used = std::any_of(lanes_.begin(), lanes_.end(), [color](const auto& lane) {
                return lane && lane->color == color;
            });
            if (!used) return color;
        }
    }

    std::vector<std::optional<Lane>> lanes_;
    std::size_t width_ = 0;
    bool truncated_ = false;
};

using FilePath = std::vector<std::string>;

FilePath split_path(std::string_view path) {
    if (path.empty() || path.size() > 4096 || path.find('\0') != path.npos ||
        path.find('\\') != path.npos || (path.size() >= 2 && path[1] == ':' &&
            ((path[0] >= 'a' && path[0] <= 'z') || (path[0] >= 'A' && path[0] <= 'Z')))) return {};

    FilePath components;
    while (true) {
        const auto separator = path.find('/');
        const auto part = path.substr(0, separator);
        if (part.empty() || part == "." || part == ".." || components.size() == 256) return {};
        const auto& name = components.emplace_back(part);
        for (std::size_t i = 0; i < name.size();) {
            const auto size = utf8_unit(name.c_str() + i);
            if (!size) return {};
            i += size;
        }
        if (separator == path.npos) return components;
        path.remove_prefix(separator + 1);
    }
}

struct FileVersion {
    git_filemode_t mode = GIT_FILEMODE_UNREADABLE;
    git_oid id{};

    bool operator==(const FileVersion& other) const {
        return mode == other.mode && (mode == GIT_FILEMODE_UNREADABLE || git_oid_equal(&id, &other.id));
    }
};

// An absent file is a valid version. A missing tree object is a repository
// error, not a deletion. Never resolve paths against the working directory.
std::optional<FileVersion> file_version(git_repository* repo, const git_commit* commit, const FilePath& path) {
    auto tree_id = *git_commit_tree_id(commit);
    for (std::size_t i = 0; i < path.size(); ++i) {
        git_tree* raw = nullptr;
        if (git_tree_lookup(&raw, repo, &tree_id) < 0) return std::nullopt;
        const GitPtr<git_tree, git_tree_free> tree(raw, git_tree_free);
        const auto* entry = git_tree_entry_byname(tree.get(), path[i].c_str());
        if (!entry) return FileVersion{};
        if (i + 1 == path.size()) {
            if (git_tree_entry_type(entry) != GIT_OBJECT_BLOB) return FileVersion{};
            return FileVersion{git_tree_entry_filemode(entry), *git_tree_entry_id(entry)};
        }
        if (git_tree_entry_type(entry) != GIT_OBJECT_TREE) return FileVersion{};
        tree_id = *git_tree_entry_id(entry);
    }
    return FileVersion{};
}

enum class Match { Changed, Unchanged, Exhausted, Error };

// Charge both visited commits and their parents, including octopus merges.
// Exact tree comparisons avoid scanning unrelated paths or loading blob data.
Match compare_file(git_repository* repo, const git_commit* commit, const FilePath& path, std::size_t& remaining) {
    if (!remaining) return Match::Exhausted;
    --remaining;
    const auto current = file_version(repo, commit, path);
    if (!current) return Match::Error;
    const auto parents = git_commit_parentcount(commit);
    if (!parents) return *current == FileVersion{} ? Match::Unchanged : Match::Changed;
    for (unsigned int i = 0; i < parents; ++i) {
        if (!remaining) return Match::Exhausted;
        --remaining;
        git_commit* raw = nullptr;
        if (git_commit_parent(&raw, commit, i) < 0) return Match::Error;
        const GitPtr<git_commit, git_commit_free> parent(raw, git_commit_free);
        if (git_oid_equal(git_commit_tree_id(commit), git_commit_tree_id(parent.get()))) continue;
        const auto previous = file_version(repo, parent.get(), path);
        if (!previous) return Match::Error;
        if (*previous != *current) return Match::Changed;
    }
    return Match::Unchanged;
}

History read_history(const std::filesystem::path& path, std::size_t limit, const FilePath* file) {
    if (path.empty()) return failure("Select a local folder to view Git history.");
    std::error_code path_error;
    if (!std::filesystem::is_directory(path, path_error)) {
        if (path_error && path_error != std::errc::no_such_file_or_directory) {
            return failure("Cannot access the Git history folder: " + display_text(path_error.message().c_str(), 512));
        }
        return failure("The Git history folder does not exist or is not a directory.");
    }

    const GitRuntime runtime;
    if (runtime.status < 0) return git_failure("Cannot initialize Git history");

    // libgit2 accepts UTF-8 paths, including on Windows. The environment-based
    // open mode could redirect a query away from the selected path.
    const auto utf8 = path.u8string();
    git_repository* opened = nullptr;
    const auto open_status = git_repository_open_ext(&opened, reinterpret_cast<const char*>(utf8.c_str()),
                                                     GIT_REPOSITORY_OPEN_NO_SEARCH, nullptr);
    const GitPtr<git_repository, git_repository_free> repo(opened, git_repository_free);
    if (open_status == GIT_ENOTFOUND) return failure("No Git repository was found for this folder.");
    if (open_status < 0) return git_failure("Cannot open the Git repository");

    git_revwalk* walker = nullptr;
    const auto walk_status = git_revwalk_new(&walker, repo.get());
    const GitPtr<git_revwalk, git_revwalk_free> walk(walker, git_revwalk_free);
    // Topological sorting preloads the entire reachable DAG. Only the full
    // repository graph needs that ordering; filtered rows have no graph edges.
    const unsigned int sorting = file ? GIT_SORT_TIME : GIT_SORT_TOPOLOGICAL | GIT_SORT_TIME;
    if (walk_status < 0 || git_revwalk_sorting(walk.get(), sorting) < 0) {
        return git_failure("Cannot start reading Git history");
    }

    History history;
    std::unordered_map<std::string, std::vector<Ref>> refs;
    const auto add_ref = [&](const git_oid* target, std::string name, RefKind kind) {
        auto [entry, inserted] = refs.try_emplace(oid_string(target));
        if (inserted && git_revwalk_push(walk.get(), target) < 0) return false;
        entry->second.push_back({std::move(name), kind});
        return true;
    };

    git_reference* raw_head = nullptr;
    const auto head_status = git_reference_lookup(&raw_head, repo.get(), "HEAD");
    const GitPtr<git_reference, git_reference_free> head(raw_head, git_reference_free);
    if (head_status < 0) return git_failure("Cannot read Git HEAD");
    constexpr std::string_view local_prefix = "refs/heads/";
    if (const auto* symbolic = git_reference_symbolic_target(head.get())) {
        const std::string_view name = symbolic;
        if (name.starts_with(local_prefix)) history.head_branch = display_text(symbolic + local_prefix.size(), 512);
    }

    git_reference* raw_resolved_head = nullptr;
    const auto resolve_status = git_reference_resolve(&raw_resolved_head, head.get());
    const GitPtr<git_reference, git_reference_free> resolved_head(raw_resolved_head, git_reference_free);
    if (resolve_status == 0) {
        if (!add_ref(git_reference_target(resolved_head.get()), "HEAD", RefKind::Head)) {
            return git_failure("Cannot read the commit referenced by Git HEAD");
        }
    } else if (resolve_status != GIT_ENOTFOUND || !git_reference_symbolic_target(head.get())) {
        return git_failure("Cannot resolve Git HEAD");
    }

    git_branch_iterator* raw_iterator = nullptr;
    const auto iterator_status = git_branch_iterator_new(&raw_iterator, repo.get(), GIT_BRANCH_ALL);
    const GitPtr<git_branch_iterator, git_branch_iterator_free> iterator(raw_iterator, git_branch_iterator_free);
    if (iterator_status < 0) return git_failure("Cannot list Git branches");
    while (true) {
        git_reference* raw_branch = nullptr;
        git_branch_t type{};
        const auto status = git_branch_next(&raw_branch, &type, iterator.get());
        const GitPtr<git_reference, git_reference_free> branch(raw_branch, git_reference_free);
        if (status == GIT_ITEROVER) break;
        if (status < 0) return git_failure("Cannot list Git branches");

        const char* name = nullptr;
        if (git_branch_name(&name, branch.get()) < 0) return git_failure("Cannot read a Git branch name");
        const auto kind = type == GIT_BRANCH_LOCAL ? RefKind::Local : RefKind::Remote;
        const auto label = display_text(name, 512);
        const auto* target = git_reference_target(branch.get());
        if (target) {
            if (!add_ref(target, label, kind)) return git_failure("Cannot read the commit referenced by " + label);
            continue;
        }

        git_reference* raw_resolved = nullptr;
        const auto resolved_status = git_reference_resolve(&raw_resolved, branch.get());
        const GitPtr<git_reference, git_reference_free> resolved(raw_resolved, git_reference_free);
        // A remote's symbolic default branch may outlive the remote-tracking ref.
        if (resolved_status == GIT_ENOTFOUND && kind == RefKind::Remote) continue;
        if (resolved_status < 0) return git_failure("Cannot resolve Git branch " + label);
        if (!add_ref(git_reference_target(resolved.get()), label, kind)) {
            return git_failure("Cannot read the commit referenced by " + label);
        }
    }

    if (refs.empty()) {
        history.empty_reason = "This Git repository has no commits on HEAD or any branch yet.";
        return history;
    }

    Graph graph;
    std::size_t remaining = 20'000;
    while (true) {
        git_oid id{};
        const auto status = git_revwalk_next(&id, walk.get());
        if (status == GIT_ITEROVER) break;
        if (status < 0) return git_failure("Cannot read Git history");

        git_commit* raw_commit = nullptr;
        const auto commit_status = git_commit_lookup(&raw_commit, repo.get(), &id);
        const GitPtr<git_commit, git_commit_free> commit(raw_commit, git_commit_free);
        if (commit_status < 0) return git_failure("Cannot read Git commit " + oid_string(&id));

        if (file) {
            const auto match = compare_file(repo.get(), commit.get(), *file, remaining);
            if (match == Match::Error) return git_failure("Cannot compare Git file at " + oid_string(&id));
            if (match == Match::Unchanged) continue;
            if (match == Match::Exhausted) {
                history.truncated = true;
                break;
            }
        }
        if (history.rows.size() == limit) {
            history.truncated = true;
            if (history.rows.empty()) history.empty_reason = "The Git history display limit is zero.";
            break;
        }

        Row row;
        row.id = oid_string(&id);
        row.summary = display_text(git_commit_summary(commit.get()), 1024);
        row.message = display_text(git_commit_message(commit.get()), 16 * 1024);
        if (const auto* author = git_commit_author(commit.get())) {
            row.author = display_text(author->name, 512);
            row.author_email = display_text(author->email, 512);
            row.author_time = author->when.time;
            row.author_offset_minutes = author->when.offset;
        }
        if (const auto it = refs.find(row.id); it != refs.end()) {
            row.refs = std::move(it->second);
            std::sort(row.refs.begin(), row.refs.end(), [](const Ref& a, const Ref& b) {
                if (a.kind != b.kind) return a.kind < b.kind;
                return a.name < b.name;
            });
        }
        if (!file) graph.append(row, commit.get());
        history.rows.push_back(std::move(row));
    }
    if (file && history.rows.empty() && history.empty_reason.empty()) {
        history.empty_reason = history.truncated ? "No file changes found before the Git history scan limit."
                                                 : "No commits changed this path on HEAD or any branch.";
    }
    history.lane_count = file && !history.rows.empty() ? 1 : graph.width();
    history.graph_truncated = graph.truncated();
    return history;
}

} // namespace

History load(const std::filesystem::path& path, std::size_t limit) {
    return read_history(path, limit, nullptr);
}

History load_file(const std::filesystem::path& repository, std::string_view relative_path, std::size_t limit) {
    const auto file = split_path(relative_path);
    if (file.empty()) return failure("Select a file with a valid repository-relative UTF-8 path.");
    return read_history(repository, limit, &file);
}

} // namespace git_history
