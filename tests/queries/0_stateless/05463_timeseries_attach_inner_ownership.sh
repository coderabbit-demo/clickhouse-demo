#!/usr/bin/env bash
# Tags: no-parallel-replicas

set -e

CURDIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=../shell_config.sh
. "$CURDIR"/../shell_config.sh

db="${CLICKHOUSE_DATABASE}_ts_owner"
trap '$CLICKHOUSE_CLIENT -q "DROP DATABASE IF EXISTS ${db} SYNC"' EXIT
$CLICKHOUSE_CLIENT -q "CREATE DATABASE ${db} ENGINE = Atomic"
outer_uuid=$($CLICKHOUSE_CLIENT -q "SELECT generateUUIDv4()")
missing_uuid=$($CLICKHOUSE_CLIENT -q "SELECT generateUUIDv4()")

$CLICKHOUSE_CLIENT --allow_experimental_time_series_table=1 --ignore_drop_queries_probability=0 --database "$db" -m <<SQL
-- Even a definition from a newer server must resolve its claimed inner UUIDs.
ATTACH TABLE missing_target UUID '${outer_uuid}' (x UInt64) ENGINE = TimeSeries
    SETTINGS version = 999 TAGS INNER UUID '${missing_uuid}'; -- { serverError INCORRECT_QUERY }
SELECT count() FROM system.tables WHERE database = currentDatabase() AND name = 'missing_target';

-- Short ATTACH and cleanup still use the real inner tables, including the legacy metrics name.
CREATE TABLE owned UUID '${outer_uuid}' ENGINE = TimeSeries SETTINGS version = 3;
INSERT INTO owned (metric_name, tags, samples) VALUES ('up', {'job':'test'}, [(1000, 1.)]);
DETACH TABLE owned SYNC;
ATTACH TABLE owned;
SELECT count() FROM timeSeriesTags(owned);
TRUNCATE TABLE owned;
SELECT count() FROM timeSeriesTags(owned);
DROP TABLE owned SYNC;
SELECT count() FROM system.tables WHERE database = currentDatabase() AND endsWith(name, '${outer_uuid}');
SQL
