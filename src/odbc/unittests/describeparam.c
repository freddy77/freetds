/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright (C) 2025  Frediano Ziglio */

/* Test SQLDescribeParam */

#include "common.h"

static void
check_int(bool cond, long int value, long int expected, const char *msg, int line)
{
	if (cond)
		return;
	fprintf(stderr, "Invalid value %ld at line %d expected %ld, check: %s\n",
		value, line, expected, msg);
	exit(1);
}

#define check_int(value, cond, expected) \
	check_int(value cond expected, value, expected, #value " " #cond " " #expected, __LINE__)

static void
check_type(bool cond, SQLSMALLINT value, SQLSMALLINT expected, const char *msg, int line)
{
	if (cond)
		return;
	fprintf(stderr, "Invalid value %d(%s) at line %d, expected %d(%s) check: %s\n",
		value, odbc_lookup_value(value, odbc_sql_types, "???"), line,
		expected, odbc_lookup_value(expected, odbc_sql_types, "???"),
		msg);
	exit(1);
}

#define check_type(value, cond, expected) \
	check_type(value cond expected, value, expected, #value " " #cond " " #expected, __LINE__)

static void
check_single_type(const char *decl, SQLSMALLINT expected_type, SQLLEN expected_size, SQLSMALLINT expected_digits, SQLSMALLINT expected_scale)
{
	char *sql;
	SQLSMALLINT num_params;
	SQLSMALLINT sql_type;
	SQLULEN size;
	SQLSMALLINT digits, scale, nullable, count;
	SQLHDESC ipd, apd;
	SQLINTEGER ind;

	odbc_reset_statement();

	odbc_command("DROP TABLE describe");
	sql = odbc_buf_asprintf(&odbc_buf, "CREATE TABLE describe(i int NOT NULL, col %s NULL)", decl);
	odbc_command(sql);

	// TODO invalid query CHKPrepare(T("INSERT INTO describe(i, col) VALUES(?, ?"), SQL_NTS, "S");
	CHKPrepare(T("INSERT INTO describe(i, col) VALUES(?, ?)"), SQL_NTS, "S");

	CHKNumParams(&num_params, "S");
	check_int(num_params, ==, 2);

	CHKGetStmtAttr(SQL_ATTR_IMP_PARAM_DESC, &ipd, sizeof(ipd), &ind, "S");
	CHKGetStmtAttr(SQL_ATTR_APP_PARAM_DESC, &apd, sizeof(apd), &ind, "S");

	/* check we have no parameters on IPD and APD */
	CHKGetDescField(ipd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);

	/* get some parameters */
	CHKDescribeParam(2, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, expected_type);
	check_int(size, ==, expected_size);
	check_int(digits, ==, expected_digits);
	check_int(nullable, ==, SQL_TRUE);
//	CHKGetDescField(ipd, 2, SQL_DESC_TYPE, &sql_type, sizeof(SQLSMALLINT), &ind, "S");
//	check_type(sql_type, ==, expected_type);
	CHKGetDescField(ipd, 2, SQL_DESC_CONCISE_TYPE, &sql_type, sizeof(SQLSMALLINT), &ind, "S");
	check_type(sql_type, ==, expected_type);
	CHKGetDescField(ipd, 2, SQL_DESC_LENGTH, &size, sizeof(SQLULEN), &ind, "S");
	check_int(size, ==, expected_size);
	CHKGetDescField(ipd, 2, SQL_DESC_PRECISION, &digits, sizeof(SQLSMALLINT), &ind, "S");
	/* TODO sligthly difference with MS driver about descriptor handling */
//	if (!odbc_driver_is_freetds())
//		check_int(digits, ==, expected_digits);
	CHKGetDescField(ipd, 2, SQL_DESC_SCALE, &scale, sizeof(SQLSMALLINT), &ind, "S");
	check_int(scale, ==, expected_scale);

	odbc_reset_statement();
	ODBC_FREE();
}

TEST_MAIN()
{
	SQLSMALLINT num_params;
	SQLSMALLINT sql_type;
	SQLULEN size;
	SQLSMALLINT digits, scale, nullable, count;
	SQLHDESC ipd, apd;
	SQLINTEGER ind;
	SQLLEN sql_nts = SQL_NTS;
	SQLINTEGER id;
	const char *env;

	odbc_conn_additional_params = "Encrypt=No;";
	odbc_connect();

	if (!odbc_db_is_microsoft() || odbc_db_version_int() < 0x0b000000u) {
		odbc_disconnect();
		printf("SQLDescribeParam implementation requires MSSQL 2012+\n");
		odbc_test_skipped();
		return 0;
	}

	odbc_command("IF OBJECT_ID('describe') IS NOT NULL DROP TABLE describe");
	odbc_command("CREATE TABLE describe(i int NOT NULL, vc VARCHAR(100) NULL, "
		     "vb VARBINARY(100) NULL, num NUMERIC(17,5) NULL)");
	odbc_reset_statement();

	CHKPrepare(T("INSERT INTO describe(i, vc, num) VALUES(?, ?, ?)"), SQL_NTS, "S");

	/* we prepared a query with 3 parameters, we should have 3 parameters */
	CHKNumParams(&num_params, "S");
	check_int(num_params, ==, 3);

	CHKGetStmtAttr(SQL_ATTR_IMP_PARAM_DESC, &ipd, sizeof(ipd), &ind, "S");
	CHKGetStmtAttr(SQL_ATTR_APP_PARAM_DESC, &apd, sizeof(apd), &ind, "S");

	/* check we have no parameters on IPD and APD */
	CHKGetDescField(ipd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);

	/* get some parameters */
	CHKDescribeParam(0, &sql_type, &size, &digits, &nullable, "E");
	CHKDescribeParam(1, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_INTEGER);
	check_int(size, ==, 10);
	check_int(digits, ==, 0);
	check_int(nullable, ==, SQL_NULLABLE);
	CHKGetDescField(ipd, 1, SQL_DESC_TYPE, &sql_type, sizeof(SQLSMALLINT), &ind, "S");
	check_type(sql_type, ==, SQL_INTEGER);
	CHKGetDescField(ipd, 1, SQL_DESC_CONCISE_TYPE, &sql_type, sizeof(SQLSMALLINT), &ind, "S");
	check_type(sql_type, ==, SQL_INTEGER);
	CHKGetDescField(ipd, 1, SQL_DESC_LENGTH, &size, sizeof(SQLULEN), &ind, "S");
	check_int(size, ==, 10);
	CHKGetDescField(ipd, 1, SQL_DESC_PRECISION, &digits, sizeof(SQLSMALLINT), &ind, "S");
	/* TODO sligthly difference with MS driver about descriptor handling */
	if (!odbc_driver_is_freetds())
		check_int(digits, ==, 10);
	CHKGetDescField(ipd, 1, SQL_DESC_SCALE, &scale, sizeof(SQLSMALLINT), &ind, "S");
	check_int(scale, ==, 0);

	CHKDescribeParam(2, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_VARCHAR);
	check_int(size, ==, 100);
	check_int(digits, ==, 0);
	check_int(nullable, ==, SQL_NULLABLE);
	CHKGetDescField(ipd, 2, SQL_DESC_TYPE, &sql_type, sizeof(SQLSMALLINT), &ind, "S");
	check_type(sql_type, ==, SQL_VARCHAR);
	CHKGetDescField(ipd, 2, SQL_DESC_CONCISE_TYPE, &sql_type, sizeof(SQLSMALLINT), &ind, "S");
	check_type(sql_type, ==, SQL_VARCHAR);
	CHKGetDescField(ipd, 2, SQL_DESC_LENGTH, &size, sizeof(SQLULEN), &ind, "S");
	check_int(size, ==, 100);
	CHKGetDescField(ipd, 2, SQL_DESC_PRECISION, &digits, sizeof(SQLSMALLINT), &ind, "S");
	if (!odbc_driver_is_freetds())
		check_int(digits, ==, 100);
	CHKGetDescField(ipd, 2, SQL_DESC_SCALE, &scale, sizeof(SQLSMALLINT), &ind, "S");
	check_int(scale, ==, 0);

	CHKDescribeParam(3, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_NUMERIC);
	check_int(size, ==, 17);
	check_int(digits, ==, 5);
	check_int(nullable, ==, SQL_NULLABLE);
	CHKGetDescField(ipd, 3, SQL_DESC_TYPE, &sql_type, sizeof(SQLSMALLINT), &ind, "S");
	check_type(sql_type, ==, SQL_NUMERIC);
	CHKGetDescField(ipd, 3, SQL_DESC_CONCISE_TYPE, &sql_type, sizeof(SQLSMALLINT), &ind, "S");
	check_type(sql_type, ==, SQL_NUMERIC);
	CHKGetDescField(ipd, 3, SQL_DESC_LENGTH, &size, sizeof(SQLULEN), &ind, "S");
	check_int(size, ==, 17);
	CHKGetDescField(ipd, 3, SQL_DESC_PRECISION, &digits, sizeof(SQLSMALLINT), &ind, "S");
	check_int(digits, ==, 17);
	CHKGetDescField(ipd, 3, SQL_DESC_SCALE, &scale, sizeof(SQLSMALLINT), &ind, "S");
	check_int(scale, ==, 5);

	CHKDescribeParam(4, &sql_type, &size, &digits, &nullable, "E");

	/* check parameters were filled on IPD */
	CHKGetDescField(ipd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 3);
	/* APD is not filled */
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);

	/*****************************************************************/

	/* preparing another query  */
	CHKPrepare(T("INSERT INTO describe(i) VALUES(?)"), SQL_NTS, "S");

	/* we prepared a query with 1 parameter, we should have 1 parameter */
	CHKNumParams(&num_params, "S");
	check_int(num_params, ==, 1);

	CHKPrepare(T("INSERT INTO describe(i, vc) VALUES(?, ?)"), SQL_NTS, "S");

	/* check we have no parameters on IPD and APD */
	/* SQLPrepare should clear them */
	CHKGetDescField(ipd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);

	CHKNumParams(&num_params, "S");

	/* check we have no parameters on IPD and APD */
	/* SQLNumParams does not affect them */
	CHKGetDescField(ipd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);

	CHKDescribeParam(1, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_INTEGER);

	/* check parameters were filled on IPD */
	CHKGetDescField(ipd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 2);
	/* APD is not filled */
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);

	/*****************************************************************/

	/* bind a parameter, see if affects SQLDescribeParam */
	CHKBindParameter(1, SQL_PARAM_INPUT, SQL_C_LONG, SQL_FLOAT, 10, 0, &id, 0, &sql_nts, "S");
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 1);

	/* what happens preparing another query ? */
	CHKPrepare(T("INSERT INTO describe(vc, i, vb) VALUES(?, ?, ?)"), SQL_NTS, "S");

	/* type do not change, set one stays */
	CHKDescribeParam(1, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_FLOAT);
	/* even this parameter remains */
	CHKDescribeParam(2, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_VARCHAR);
	/* additional parameter are not read from server */
	/* "SQL error 07009 -- [Microsoft][ODBC Driver 18 for SQL Server]Invalid Descriptor Index" */
	CHKDescribeParam(3, &sql_type, &size, &digits, &nullable, "E");

	CHKGetDescField(ipd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 2);
	/* APD remains */
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 1);

	/*****************************************************************/

	/* try to reset APD */
	CHKSetDescField(apd, 1, SQL_DESC_COUNT, (SQLPOINTER) 0, SQL_IS_SMALLINT, "S");

	CHKPrepare(T("INSERT INTO describe(i) VALUES(?)"), SQL_NTS, "S");

	/* parameter is not overridden */
	CHKDescribeParam(1, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_FLOAT);

	CHKGetDescField(ipd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 2);
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);

	/*****************************************************************/

	/* try to reset parameters */
	CHKFreeStmt(SQL_RESET_PARAMS, "S");

	CHKPrepare(T("INSERT INTO describe(i) VALUES(?)"), SQL_NTS, "S");

	/* parameter is overridden */
	CHKDescribeParam(1, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_INTEGER);

	CHKGetDescField(ipd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 1);
	CHKGetDescField(apd, 0, SQL_DESC_COUNT, &count, sizeof(count), &ind, "S");
	check_int(count, ==, 0);

	/*****************************************************************/

	/* check what happens if connection is busy (no MARS, pending data) */
	env = getenv("ODBC_MARS");
	if (!env || atoi(env) == 0) {
		SQLHSTMT stmt;

		CHKAllocStmt(&stmt, "S");

		SWAP_STMT(stmt);
		CHKExecDirect(T("SELECT * FROM sysobjects(NOLOCK)"), SQL_NTS, "S");

		SWAP_STMT(stmt);
		CHKPrepare(T("INSERT INTO describe(vc) VALUES(?)"), SQL_NTS, "S");

		CHKDescribeParam(1, &sql_type, &size, &digits, &nullable, "E");
		odbc_read_error();
		if (strcmp(odbc_sqlstate, "07009") != 0) {
			fprintf(stderr, "Unexpected sql state returned: %s\n", odbc_sqlstate);
			odbc_disconnect();
			exit(1);
		}

		SWAP_STMT(stmt);
		CHKMoreResults("SNo");
		CHKMoreResults("No");
		CHKFreeStmt(SQL_DROP, "S");

		SWAP_STMT(stmt);
	}

	/*****************************************************************/

	/* prepare a stored procedure */
	CHKPrepare(T("{?=call sp_tables(?)}"), SQL_NTS, "S");

	CHKDescribeParam(1, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_INTEGER);
	check_int(size, ==, 10);
	check_int(digits, ==, 0);
	check_int(nullable, ==, SQL_NULLABLE);
	CHKDescribeParam(2, &sql_type, &size, &digits, &nullable, "S");
	check_type(sql_type, ==, SQL_WVARCHAR);
	check_int(size, ==, 384);
	check_int(digits, ==, 0);
	check_int(nullable, ==, SQL_NULLABLE);

	check_single_type("TEXT", SQL_LONGVARCHAR, 0x7fffffff, 0, 0);
	check_single_type("NTEXT", SQL_WLONGVARCHAR, 0x3fffffff, 0, 0);
	check_single_type("MONEY", SQL_DECIMAL, 19, 4, 4);
	check_single_type("SMALLMONEY", SQL_DECIMAL, 10, 4, 4);
//	check_single_type("VARCHAR(MAX)", SQL_VARCHAR, 0, 0, 0);
//	check_single_type("NVARCHAR(MAX)", SQL_WVARCHAR, 0, 0, 0);
//	check_single_type("DATETIME", SQL_TYPE_TIMESTAMP, 23, 3, 3);
//	check_single_type("SMALLDATETIME", SQL_TYPE_TIMESTAMP, 16, 0, 0);
//	check_single_type("DATETIME2(5)", SQL_TYPE_TIMESTAMP, 25, 5, 5);

	// TODO try to understand which output get into sql type and others
	// suggested_tds_type_id for type
	// also suggested_precision and sugested_scale (like NUMERIC but also for INT)
	// for varchar length from suggested_tds_length
	// "name" could be useful to check which argument


	// TODO check if query cannot return types (see examples from MS
	// sp_describe_undeclared_parameters)
	// For instance SELECT 1 WHERE ? = ?

	// TODO check stored procedure calls not returning value

	/*****************************************************************/

	/* cleanup */
	odbc_command("DROP TABLE describe");

	odbc_disconnect();
	return 0;
}
