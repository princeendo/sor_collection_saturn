#!/bin/sh
set -eu

# Yaul's make-iso invokes its configured tool in mkisofs emulation mode.
if [ "${1-}" != -as ] || [ "${2-}" != mkisofs ]; then
    printf 'Expected xorriso -as mkisofs\n' >&2
    exit 2
fi
shift 2
exec /usr/bin/xorriso -as mkisofs --set_all_file_dates "=$SOURCE_DATE_EPOCH" "$@"
