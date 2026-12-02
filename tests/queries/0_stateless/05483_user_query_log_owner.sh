#!/usr/bin/env bash

CUR_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=../shell_config.sh
. "$CUR_DIR"/../shell_config.sh

set -e

user="user_05483_${CLICKHOUSE_DATABASE}"
query_id="05483_user_query_log_${CLICKHOUSE_DATABASE}"
cleanup()
{
    ${CLICKHOUSE_CLIENT} --query "DROP USER IF EXISTS ${user}"
}
trap cleanup EXIT

${CLICKHOUSE_CLIENT} --query "CREATE USER ${user} IDENTIFIED WITH no_password"
${CLICKHOUSE_CLIENT} --log_queries 1 --query "SELECT 1 FORMAT Null"
${CLICKHOUSE_CLIENT} --query "SYSTEM FLUSH LOGS query_log"

# Seed historical records, including rows where the recorded initiator and execution user disagree.
${CLICKHOUSE_CLIENT} --query "
    INSERT INTO system.query_log (query_id, user, initial_user) VALUES
        ('${query_id}', '${user}', '${user}'),
        ('${query_id}', '${user}', ''),
        ('${query_id}', 'other_05483', '${user}'),
        ('${query_id}', '${user}', 'other_05483'),
        ('${query_id}', 'other_05483', 'other_05483')"

${CLICKHOUSE_CLIENT} --user "${user}" --query "
    SELECT count(), countIf(initial_user = '')
    FROM system.user_query_log
    WHERE query_id = '${query_id}'"
