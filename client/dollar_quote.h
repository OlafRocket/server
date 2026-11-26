/* Copyright (c) 2026, MariaDB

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

#ifndef CLIENT_DOLLAR_QUOTE_INCLUDED
#define CLIENT_DOLLAR_QUOTE_INCLUDED

/*
  Dollar-quoted string literals, as the client programs see them.

    $$text$$
    $tag$text$tag$

  The rules are those of the server (Lex_input_stream::
  scan_dollar_quoted_text in sql/sql_lex.cc). The client programs follow
  them to find the end of a statement: inside a dollar-quoted string
  there are no statement delimiters, no quotes, no comments and no
  client commands. The statement delimiter of the client is tested
  first: with DELIMITER $$ a "$$" ends the statement and a string needs
  a tag.
*/

#include <string.h>

/**
  Whether a character can be part of a tag.
  @param c      The character
  @param first  Whether it is the first character of the tag
*/
static inline bool dollar_quote_is_tag_char(char c, bool first)
{
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
         (!first && c >= '0' && c <= '9');
}


/**
  Whether a '$' that follows the given character starts a token.
  The server reads a dollar-quoted string only at the start of a token:
  "a$$", "t.$a$" and "@$a$" are identifiers.
  @param prev  The character before the '$', 0 at the start of the input
*/
static inline bool dollar_quote_can_start_after(unsigned char prev)
{
  return !(prev >= 0x80 ||
           (prev >= 'a' && prev <= 'z') || (prev >= 'A' && prev <= 'Z') ||
           (prev >= '0' && prev <= '9') ||
           prev == '_' || prev == '$' || prev == '@' || prev == '.');
}


/**
  Length of the opening delimiter that starts at a '$'.
  @param pos  The '$'
  @param end  End of the input
  @return The length of "$$" or "$tag$", 0 if pos does not start one
*/
static inline size_t dollar_quote_delimiter_length(const char *pos,
                                                   const char *end)
{
  const char *p= pos + 1;
  while (p < end && dollar_quote_is_tag_char(*p, p == pos + 1))
    p++;
  return (p < end && *p == '$') ? (size_t) (p + 1 - pos) : 0;
}


/**
  Find the end of a dollar-quoted string.
  @param pos     The opening delimiter
  @param length  Its length
  @param end     End of the input
  @return The position after the closing delimiter, NULL if there is none
*/
static inline const char *dollar_quote_find_end(const char *pos,
                                                size_t length,
                                                const char *end)
{
  for (const char *p= pos + length; (size_t) (end - p) >= length; p++)
  {
    if (!(p= (const char *) memchr(p, '$', (size_t) (end - p))) ||
        (size_t) (end - p) < length)
      break;
    if (!memcmp(p, pos, length))
      return p + length;
  }
  return NULL;
}

#endif /* CLIENT_DOLLAR_QUOTE_INCLUDED */
