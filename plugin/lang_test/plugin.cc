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
   Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1335  USA */

/*
  A language plugin for the tests of the server: the language TEST.

  A body is one of:

    arg N     The function returns its parameter number N (from 1).
    error     The body does not compile.
    <text>    The function returns the text.

  A procedure is not implemented: the "not supported" answer of the
  base class is what the tests see.
*/

#define MYSQL_SERVER

#include <my_global.h>
#include <sql_class.h>
#include <sp_rcontext.h>
#include <mysql/plugin_language.h>


class Language_routine_test: public Language_routine
{
  String m_text;                 // The text to return, if m_arg is 0
  uint m_arg;                    // The parameter to return, from 1

public:
  Language_routine_test(): m_arg(0) { }

  bool init(const Language_routine_def &def)
  {
    const char *body= def.body.str;
    size_t length= def.body.length;

    if (length == 5 && !memcmp(body, "error", 5))
    {
      my_error(ER_PARSE_ERROR, MYF(0),
               "The body of a TEST routine does not compile", body, 1);
      return true;
    }
    if (length > 4 && !memcmp(body, "arg ", 4))
    {
      for (size_t i= 4; i < length; i++)
      {
        if (body[i] < '0' || body[i] > '9' || m_arg > 1000)
        {
          m_arg= 0;
          break;
        }
        m_arg= m_arg * 10 + (uint) (body[i] - '0');
      }
      if (m_arg)
        return false;
    }
    return m_text.copy(body, length, def.body_charset);
  }

  bool call_function(THD *thd, const Language_call &call) override
  {
    if (!m_arg)
    {
      call.return_value->set_notnull();
      call.return_value->store(m_text.ptr(), m_text.length(),
                               m_text.charset());
      return thd->is_error();
    }
    if (m_arg > call.params->argument_count())
    {
      my_error(ER_WRONG_ARGUMENTS, MYF(0), "TEST routine: arg");
      return true;
    }
    Item *arg= call.params->get_parameter(m_arg - 1);
    arg->save_in_field(call.return_value, false);
    return thd->is_error();
  }
};


class Language_handler_test: public Language_handler
{
public:
  Language_routine *compile(THD *thd, const Language_routine_def &def) override
  {
    Language_routine_test *routine= new Language_routine_test();
    if (routine && routine->init(def))
    {
      delete routine;
      routine= NULL;
    }
    return routine;
  }
};


static Language_handler_test language_handler_test;

static struct st_mariadb_language plugin_descriptor_language_test=
{
  MariaDB_LANGUAGE_INTERFACE_VERSION,
  &language_handler_test
};


maria_declare_plugin(lang_test)
{
  MariaDB_LANGUAGE_PLUGIN,      // the plugin type (see include/mysql/plugin.h)
  &plugin_descriptor_language_test, // pointer to type-specific plugin descriptor
  "TEST",                       // plugin name: the name of the language
  "MariaDB Corporation",        // plugin author
  "Routine language TEST",      // the plugin description
  PLUGIN_LICENSE_GPL,           // the plugin license (see include/mysql/plugin.h)
  0,                            // Pointer to plugin initialization function
  0,                            // Pointer to plugin deinitialization function
  0x0100,                       // Numeric version 0xAABB means AA.BB version
  NULL,                         // Status variables
  NULL,                         // System variables
  "1.0",                        // String version representation
  MariaDB_PLUGIN_MATURITY_EXPERIMENTAL // Maturity(see include/mysql/plugin.h)*/
}
maria_declare_plugin_end;
