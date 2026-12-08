# C style

- Begin every project C source file in `src/` with the exact prologue below, including the initial blank line.
- Use `#include "GlobalData.h"` as the sole include in each project C source file. Add shared system and project includes to `src/GlobalData.h`, including standard headers such as `<math.h>`.
- Name globals for what they store or control. Use descriptive names consistently in declarations, definitions, and call sites.
- Declare or define one variable per line, repeating the type for each variable.
- Put local variable declarations at the top of the function. Declare structs first, then leave a blank line before the other locals, including `S16`, `U32`, and `PTR`. Leave a blank line before executable statements. Write initial values as separate assignments, such as `c1 = 0;`, at the point where the values are needed.
- Within each local declaration group, sort independent declarations from longest to shortest. Count the whole declaration with alignment spacing collapsed, and keep equal-length declarations in their existing order.
- In an `if` condition, write a null pointer check as `if ( ! pointer )`.
- In conditions, test Boolean flags directly. Write `if ( flag )` for a true check and `if ( ! flag )` for a false check.
- Enclose return values in parentheses with no space between `return` and the opening parenthesis. Write `return( NULL );` or `return( expression );`. Use `return;` for a return without a value.
- Put a blank line before a return that follows another statement. Omit the blank line immediately after a brace, and keep comments that describe the return with it.
- Put braces around every `if`, `else`, `while`, `do`, `for`, and `switch` body. Put each brace on its own line at the same indentation as the controlling statement. Keep `else if` on one line and keep the trailing `while ( ... );` with its `do` block.
- Give each `case` and `default` label its own braced block. Align both braces with the label and put a blank line between consecutive blocks. Preserve fallthrough when labels share a body.
- Put a blank line before and after a control block when it borders other statements. Omit the blank line next to an enclosing brace and between parts of an `if`/`else` chain.
- In `if`, `while`, and `for` conditions, put parentheses around each check joined by `&&` or `||`. Preserve the grouping of mixed operators. A single check uses the condition's existing parentheses.

```c

/*
** 
** Directory Opus 4
** Original GPL release version 4.12
** Copyright 1993-2000 Jonathan Potter
** 
** This program is free software; you can redistribute it and/or
** modify it under the terms of the GNU General Public License
** as published by the Free Software Foundation; either version 2
** of the License, or (at your option) any later version.
** 
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
** 
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
** 
** All users of Directory Opus 4 distributed under the GPL may be entitled
** to upgrade to the latest versions of Directory Opus at a reduced price.
** Please see http://www.gpsoft.com.au for more information.
** 
** The release of Directory Opus 4 under the GPL in NO WAY affects
** the existing commercial status of Directory Opus 5.
** 
*/

// --

#include "GlobalData.h"

// --

```

```c
if ( ( (F32)y < lastY ) || ( (F32)y >= firstY ) )
{
	return( NULL );
}
```
