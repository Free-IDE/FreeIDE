#!/usr/bin/env bash
# Keep the original exit status and surface useful diagnostics in the checks UI.
set -uo pipefail
log=$(mktemp) || exit 1
trap 'rm -f "$log"' EXIT
if "$@" 2>&1 | tee "$log"; then
    exit 0
else
    status=$?
fi
awk '
    function report(line) {
        sub(/\r$/, "", line)
        gsub(/%/, "%25", line)
        if (line !~ /^[[:space:]]*$/ && line !~ /::|https?:\/\// && length(line) < 600 && count < 8) {
            print "::error::" line
            count++
        }
    }
    /CMake Error|[Ee]rror[: ]|fatal:|FAILED:|undefined reference|not found|cannot find|[Ff]ailed to|No such file/ { remaining=3 }
    remaining > 0 { report($0); remaining-- }
    END { if (!count) print "::error::Build step failed. See the command output for details." }
' "$log"
exit "$status"
