/*
   Copyright (c) 2026, MariaDB

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1335  USA */

#ifndef SQL_RETURNING_INTO_INCLUDED
#define SQL_RETURNING_INTO_INCLUDED

#include "sql_class.h"

class select_dumpvar;
struct TABLE_LIST;
struct TABLE;

/**
  @class Returning_into - the INTO clause of UPDATE..RETURNING..INTO

  It owns the INTO target list (select_dumpvar), and has the checks of
  the statement that are done before an AUTO partition is created.

  It is also a rewritable part of the statement text, for the binary log.
  A statement of a stored routine is written to the binary log as its
  text, with the SP variables replaced by NAME_CONST() calls, see
  subst_spvars(). The INTO targets are not values, and the slave does not
  have them (or has no such SP variables). If a target is not a user
  variable, the INTO targets are replaced with NULL for the binary log, which
  makes the slave execute the statement with the same checks as the master
  (a single row), and discard the row. The replaced text is the targets:
  from the end of the INTO keyword to the end of the statement.
*/
class Returning_into: public Rewritable_query_parameter
{
  /*
    The target list. It is created by the parser, is owned by LEX::result
    and is the same for all executions of a prepared statement or a routine.
    NULL if the statement has no INTO.
  */
  select_dumpvar *m_result;

public:
  Returning_into()
    :m_result(nullptr)
  { }

  bool is_set() const { return m_result != nullptr; }
  select_dumpvar *result() const { return m_result; }
  void set_result(select_dumpvar *res) { m_result= res; }

  /**
    Set the text that is replaced in the binary log: the INTO targets,
    in the text of a statement of a stored routine.
    @param pos  the offset of the targets in the text of the statement
    @param len  the length of the targets
  */
  void set_replaced_text(uint pos, uint len)
  {
    pos_in_query= pos;
    len_in_query= len;
  }

  bool append_for_log(THD *, String *str) override
  { return str->append(STRING_WITH_LEN(" NULL")); }

  /*
    Check the statement before an AUTO partition of the updated table
    is created, so that a statement which fails later does not leave
    a partition on the primary only: the number of the INTO targets
    against RETURNING *, and the statements that are rejected as
    multi-table UPDATE.
    @returns true (and raises an error) if the statement is rejected
  */
  bool check_before_partition_creation(THD *thd, TABLE_LIST *table_list,
                                       const TABLE *table);
  /*
    Reject a statement that updates a table with AUTO partitions and uses
    a view in a subquery. Such a view can refer to the updated table, which
    makes the statement a multi-table UPDATE. It is not known before
    the view is opened, and opening it comes after the AUTO partitions are
    created. It is checked every time the table is opened, not only when
    a partition is due, so the result does not depend on the time.
    @returns true (and raises an error) if the statement is rejected
  */
  bool check_views_with_auto_partitions(THD *thd,
                                        const TABLE_LIST *table_list);
  /*
    Check if the WHERE clause has a subquery that can make the statement
    a multi-table UPDATE (now: an IN or =ANY subquery that can be converted
    to a semi-join, at the AND-top-level). It is a syntactic check, so it
    can reject a statement that the optimizer would not convert, and it does
    not depend on optimizer_switch.
  */
  bool where_may_make_multitable(THD *thd) const;
};


#endif /* SQL_RETURNING_INTO_INCLUDED */
