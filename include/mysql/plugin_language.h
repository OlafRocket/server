#ifndef MARIADB_PLUGIN_LANGUAGE_INCLUDED
#define MARIADB_PLUGIN_LANGUAGE_INCLUDED
/* Copyright (C) 2026, MariaDB

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1335  USA */

/**
  @file

  Language Plugin API.

  This file defines the API for server plugins that implement stored
  routines in a language other than SQL.
*/

#ifdef __cplusplus

#include <mysql/plugin.h>
#include <m_string.h>
#include <m_ctype.h>

/*
  API for language plugins. (MariaDB_LANGUAGE_PLUGIN)

  A language plugin gives a language to stored routines whose body is not
  SQL/PSM. The name of the plugin is the name of the language, the word
  that follows LANGUAGE in the definition of a routine.

  The server keeps what is SQL: the definition of the routine, the catalog,
  name resolution, privileges, the conversion of arguments and of the
  result. The plugin receives the body as text, compiles it, and is called
  to run it.

    Language_handler   The language. One object per plugin.
    Language_routine   One compiled routine. Made by
                       Language_handler::compile(), owned by the server.

  The interface uses types of the server (THD, Field, sp_rcontext). A
  plugin is built for one server version, as a function plugin is.

  A method returns true on failure, after it has reported an error with
  my_error(). No C++ exception leaves a method: the plugin turns an error
  of the language into a server error.
*/

#define MariaDB_LANGUAGE_INTERFACE_VERSION (MYSQL_VERSION_ID << 8)

class THD;
class Field;
class sp_pcontext;
class sp_rcontext;
class Sp_handler;
class Column_definition;
struct st_sp_chistics;


/**
  The definition of a routine, as Language_handler::compile() receives it.
  The members are valid during the call only.
*/
struct Language_routine_def
{
  const Sp_handler *kind;           ///< Function, procedure, ...
  LEX_CSTRING db;                   ///< Schema of the routine
  LEX_CSTRING name;                 ///< Name of the routine
  LEX_CSTRING body;                 ///< The body as written, without quoting
  CHARSET_INFO *body_charset;       ///< Character set of the body
  const sp_pcontext *params;        ///< Parameters: names, types, modes
  const Column_definition *returns; ///< Return type, NULL for a procedure
  const st_sp_chistics *chistics;   ///< DETERMINISTIC, data access, security
  unsigned long long sql_mode;      ///< sql_mode of the definition
  bool aggregate;                   ///< CREATE AGGREGATE FUNCTION
};


/**
  One call of a routine.

  The server has evaluated the arguments and has stored each one in a
  field of the type that the parameter was declared with:
  params->get_parameter(i). A procedure assigns the fields of its OUT and
  INOUT parameters; the server passes them on to the caller.
*/
struct Language_call
{
  sp_rcontext *params;              ///< The parameters, as typed fields
  Field *return_value;              ///< Result of a function, else NULL
};


/**
  A compiled routine.

  The object belongs to the routine cache entry of one session and is
  used by one thread at a time. It holds what the plugin needs to run
  the body. The server deletes it when the cache entry is dropped. As
  long as the object exists, the server holds a reference to the plugin.

  The base class answers every kind of call with "not supported": a
  language implements the kinds that it offers.
*/
class Language_routine
{
public:
  virtual ~Language_routine() = default;

  /**
    Run the body of a function and store the result in call.return_value.
    @retval false  OK
    @retval true   Error, reported
  */
  virtual bool call_function(THD *thd, const Language_call &call);

  /**
    Run the body of a procedure.
    @retval false  OK
    @retval true   Error, reported
  */
  virtual bool call_procedure(THD *thd, const Language_call &call);

protected:
  Language_routine() = default;
};


/**
  A language.
*/
class Language_handler
{
public:
  virtual ~Language_handler() = default;

  /**
    Compile the body of a routine.

    Called whenever the server parses the definition of the routine: when
    CREATE is executed, where an error refuses the statement, and when the
    routine is loaded into the routine cache of a session.

    @param thd  Current thread
    @param def  The definition. Valid during the call only

    @return The compiled routine, or NULL after an error was reported
  */
  virtual Language_routine *compile(THD *thd,
                                    const Language_routine_def &def)= 0;

protected:
  Language_handler() = default;
};


/**
  Language plugin descriptor
*/
struct st_mariadb_language
{
  int interface_version;
  Language_handler *handler;
};


#endif /* __cplusplus */

#endif /* MARIADB_PLUGIN_LANGUAGE_INCLUDED */
