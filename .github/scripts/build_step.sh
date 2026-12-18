#!/usr/bin/env bash
# Preserve the command's status and report its actionable diagnostics on the run page.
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
        sub(/^[[:space:]]+/, "", line)
        if (line == "" || line ~ /^-- |^Traceback |^File "|^subprocess\.CalledProcessError|^::/ || seen[line]++) return
        gsub(/https?:\/\/[^[:space:]]+/, "[URL]", line)
        gsub(/%/, "%25", line)
        print "::error::" substr(line, 1, 500)
        count++
    }
    {
        sub(/\r$/, "")
        if ($0 ~ /^-- /) next
        tail[total++ % 16]=$0
        if ($0 ~ /CMake Error|[Ee]rror[: ]|fatal:|undefined reference|Undefined symbols|cannot find|[Ff]ailed to|No such file|\[error\]|: command not found/ && $0 !~ /CalledProcessError/) {
            context=3
        }
        if (context > 0) { errors[found++]=$0; context-- }
    }
    END {
        for (i=0; i<found && count<7; i++) report(errors[i])
        for (i=total-1; i>=0 && i>=total-16 && count<9; i--) report(tail[i % 16])
        if (!count) print "::error::Build step failed. See the command output for details."
    }
' "$log"
exit "$status"
