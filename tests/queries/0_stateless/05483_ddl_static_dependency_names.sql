SET allow_experimental_alias_table_engine = 1;
SET check_referential_table_dependencies = 1;

CREATE TABLE ddl_dep_target (id UInt32) ENGINE = Memory;
INSERT INTO ddl_dep_target VALUES (1);

CREATE TABLE ddl_dep_alias ENGINE = Alias(concat(currentDatabase(), concat('.ddl_', 'dep_target')));
SELECT id FROM ddl_dep_alias;
DROP TABLE ddl_dep_target; -- { serverError HAVE_DEPENDENT_OBJECTS }
DROP TABLE ddl_dep_alias;

-- A name computed by the engine should still be registered after argument normalization.
CREATE TABLE ddl_dep_alias ENGINE = Alias(lower('DDL_DEP_TARGET'));
SELECT id FROM ddl_dep_alias;
DROP TABLE ddl_dep_target; -- { serverError HAVE_DEPENDENT_OBJECTS }
DROP TABLE ddl_dep_alias;
DROP TABLE ddl_dep_target;

-- Cycle checks must also see dependencies whose names only become known in the storage factory.
CREATE TABLE ddl_dep_buffer_a (id UInt32)
    ENGINE = Buffer(currentDatabase(), ddl_dep_buffer_b, 16, 10, 100, 10000, 1000000, 10000000, 100000000);
CREATE TABLE ddl_dep_buffer_b (id UInt32)
    ENGINE = Buffer(currentDatabase(), lower('DDL_DEP_BUFFER_A'), 16, 10, 100, 10000, 1000000, 10000000, 100000000); -- { serverError INFINITE_LOOP }
DROP TABLE ddl_dep_buffer_a;
