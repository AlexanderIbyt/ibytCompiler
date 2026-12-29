# Db

**A small database with tables and typed columns, kept in memory and in the file data.db (Linux, no libc).**

## Include

```
import <Basic.ibyt>
import <Sys.ibyt>
import <String.ibyt>
import <Db.ibyt>
```

Call: `call Db.Method(...)` (register lists and effects are given at the methods below). Db needs `Basic`, `Sys` and `String` (import them yourself, modules do not import each other).

## Overview

```text
Purpose:    Tables with columns of the types flag, int, time, float and text. Rows are packed: a flag takes 1 bit, a number 32 bits, the length of a
            text 12 bits, the texts follow without gaps. A row with five short texts takes about 60 bytes. Every change is written to data.db at once
            (a journal: schema, rows and delete marks one after another, each with a checksum); Open reads it back, Compact shrinks it.
Types:      1 flag (1 bit), 2 int (32 bit with sign; the size is the number of places after the point, for display and import), 3 time (32 bit, seconds
            since 1970), 4 float (32 bit float; the size is the number of places), 5 text (at most 512 characters, the size is the longest text).
Limits:     16 tables, 32 columns per table, about 16 MB of rows, ids up to 262143. Names of tables and columns have at most 24 characters.
Cells:      A row is built and read in the "cells" (one per column): Clear empties them, SetInt, SetText, SetField fill them, Save writes them as a new
            row; Load puts a stored row into the cells, GetInt, GetText, CellText read them. Columns are numbered from 0 in the order of ColAdd.
Owner:      Every row belongs to an owner (a number, for example the number of a user from Auth). Next walks through the rows of one owner;
            ANYOWNER (0x7FFFFFFF) means every owner.
Data:       dbPub64.Tab, Owner, Id   table, owner and id of the row in the cells (after Load or Next)
            dbPub64.Cursor           the place to continue with for the next Next call
            dbPub64.Live, Dead       rows that exist; bytes of old versions in the rows (Compact removes them)
            dbPub64.Sync             1 (default): fsync after every change; 0: faster, but a power failure can lose the last changes
            dbPub64.Error            0 ok, 1 no room, 2 not found, 3 wrong input, 4 file error, 5 not a Db 0.2 file
            dbPub64.Bad, Imported    cells that did not convert (type change, import); rows added by the last CsvImport
            dbPub64.Dec, Max         decimals and longest text of the column asked with ColInfo
Defines:    TABMAX 16, COLMAX 32, TEXTMAX 512, CELLSIZE 520, ROWSMAX 16000000, IDMAX 262144, ANYOWNER 0x7FFFFFFF
Notes:      A replaced row moves behind the others in Next (the new version is appended). The whole file is read into memory at Open.
            Without Open the database lives in memory only (dbPub64.Fd = 0).
```

## Methods

### `Db.Open(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*

```text
Open: opens data.db (it is created if it does not exist) and reads the whole journal into memory. Carry = 0: dbPub64.Error tells why.
```

### `Db.Compact(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*

```text
Compact: writes a new file with only what is alive (schema, then the newest version of every row) and lets it replace data.db. Afterwards Rows
is packed as well. A power failure leaves either the old or the new file. Carry = 0: file error (nothing changed).
```

### `Db.TableAdd(base, temp, work, index, focus counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Name`

```text
TableAdd: new table. $pBase = name (at most 24 characters). Carry = 1: $counter = table number.
```

### `Db.TableRename(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $temp@Name`

```text
TableRename: renames the table $base to the name $temp (at most 24 characters).
```

### `Db.TableDrop(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table`

```text
TableDrop: removes the table $base with all its rows and columns.
```

### `Db.TableInfo(base, temp, work, index, focus counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table`

```text
TableInfo: is the table $base in use? Carry = 1: $counter = the address of its name (0 terminated).
```

### `Db.ColAdd(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $temp@Type, $work@Size, $slot@Name`

```text
ColAdd: new column. $base = table, $temp = type (1 flag, 2 int, 3 time, 4 float, 5 text), $work = size (text: longest text 1..512, int and float: decimals 0..9),
$slot = name (at most 24 characters). Carry = 1: $counter = column number. A table that already has rows is rebuilt (the new cell is empty).
```

### `Db.ColRename(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $temp@Col, $work@Name`

```text
ColRename: renames the column $temp of the table $base to the name $work (at most 24 characters).
```

### `Db.ColDrop(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $temp@Col`

```text
ColDrop: removes the column $temp of the table $base and its data from every row.
```

### `Db.ColChange(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $temp@Col, $work@Type, $slot@Size, $value@Try`

```text
ColChange: changes the type of the column $temp of the table $base. $work = new type, $slot = size (text: longest text, int and float: decimals).
$value = 1: only try (nothing changes). Carry = 1: done, $counter = the number of cells that did not convert (they became 0 or empty).
```

### `Db.ColInfo(base, temp, work, index, focus counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $temp@Col`

```text
ColInfo: is column $temp of the table $base in use? Carry = 1: $counter = its type, dbPub64.Dec = decimals, dbPub64.Max = longest text.
```

### `Db.ColNamePtr(base, temp, work, index, focus counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $temp@Col`

```text
ColNamePtr: the address of the name of column $temp of the table $base. $counter = the address (0 terminated).
```

### `Db.Clear(base, work, index, value)`

*method*  ·  prepare `$base@Table`

```text
Clear: empties all cells and sets the table of the row. $base = table.
```

### `Db.SetInt(base, temp)`

*method*  ·  prepare `$base@Col, $temp@Value`

```text
SetInt: sets the number, flag, time or float bits of column $base to $temp.
```

### `Db.SetText(base, temp, work, index, counter, slot, value, item)`

*method*  ·  prepare `$base@Col, $temp@Text`

```text
SetText: sets the text of column $base to the text $temp. A longer text is cut to the size of the column.
```

### `Db.SetField(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Col, $temp@Text`

```text
SetField: puts the text $temp into column $base of the cells (as an import does: an int with its decimals, a flag from 0/1/yes/no, a text cut to its size).
Carry = 1: it fitted. Carry = 0: the cell stays 0 or empty (counted in dbPub64.Bad).
```

### `Db.GetInt(base, focus counter, value, unit)`

*method*  ·  prepare `$base@Col`

```text
GetInt: value of column $base. An int is read with its sign, the other types as they are stored (flag 0/1, time and float bits). $counter = the value.
```

### `Db.GetText(base, focus counter)`

*method*  ·  prepare `$base@Col`

```text
GetText: address of the text of column $base in the cells. $counter = the address of the 0-terminated text.
```

### `Db.CellText(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Col, $temp@Dest`

```text
CellText: the cell of column $base as text, copied to $temp (an int with its decimals, a flag 0 or 1, a float as text, a text as it is).
```

### `Db.Save(base, temp, work, index, focus counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $temp@Owner`

```text
Save: the cells become a new row of the table $base for the owner $temp. Carry = 1: $counter = the new id.
```

### `Db.Load(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Id`

```text
Load: loads the row $base into the cells. Carry = 1: found.
```

### `Db.Replace(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Id`

```text
Replace: the cells replace the row $base (its table and owner are the ones in dbPub64, as after Load). Carry = 1: done.
```

### `Db.Delete(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Id`

```text
Delete: removes the row $base. Carry = 1: done.
```

### `Db.Next(base, temp, work, index, focus counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $temp@Owner, $work@From`

```text
Next: the next row of the table $base and the owner $temp (ANYOWNER: every owner), starting at the place $work (the first time 0).
Carry = 1: $counter = id, the row is in the cells, dbPub64.Cursor = the place to continue with.
```

### `Db.CsvExport(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $pTemp@Path`

```text
CsvExport: writes the table $base as a CSV file with the name $temp (it is replaced). Carry = 1: done.
```

### `Db.CsvImport(base, temp, work, index, counter, slot, value, unit, item, admin)`

*method*  ·  prepare `$base@Table, $pTemp@Path, $work@Owner`

```text
CsvImport: reads the CSV file $temp into the table $base for the owner $work. The first line holds the column names (a column that is not in the table is
skipped, a column that is not in the file stays empty); ; or , separates the fields. Cells that do not fit their column become 0 or empty and are
counted in dbPub64.Bad. Carry = 1: dbPub64.Imported = the number of rows added.
```

### `Db.GetBits(_, keep base, keep temp, keep work, focus counter, item, admin)`

*asm method*  ·  prepare `$base@Area, $temp@Bit, $work@Width`

```text
GetBits: $base = start of a bit area, $temp = bit position, $work = width (1..32). $counter = the value.
```

### `Db.PutBits(_, keep base, keep temp, keep work, keep value, item, admin)`

*asm method*  ·  prepare `$base@Area, $temp@Bit, $work@Width, $value@Number`

```text
PutBits: $base = start of a bit area, $temp = bit position, $work = width (1..32), $value = the value (cut to the width).
```

## Example

```
ibyt_regcheck
import <Basic.ibyt>
import <Sys.ibyt>
import <String.ibyt>
import <Db.ibyt>

// Add - store one person in table 0 for owner 1: $base = pointer to the name, $work = age
prepare $base@Name, $work@Age
private methode Add(base, temp, work, index, counter, slot, value, unit, item, admin, xmm2, xmm3){
    $xmm2: $base                                         // the calls change every register: name and age wait in xmm registers
    $xmm3: $work
    prepare $base@Table: 0
    call Db.Clear(base, work, index, value)
    $temp@Text: $xmm2
    prepare $base@Col: 0, $temp@Text
    call Db.SetText(base, temp, work, index, counter, slot, value, item)
    $temp@Value: $xmm3
    prepare $base@Col: 1, $temp@Value
    call Db.SetInt(base, temp)
    prepare $base@Table: 0, $temp@Owner: 1
    call Db.Save(base, temp, work, index, focus counter, slot, value, unit, item, admin)
}

Start{
    call Db.Open(base, temp, work, index, counter, slot, value, unit, item, admin)    // data.db is created if it is missing
    goto_flag not_carry Failed

    prepare $base@Table: 0                               // does the file hold the table already (second run)?
    call Db.TableInfo(base, temp, work, index, focus counter, slot, value, unit, item, admin)
    goto_flag carry More                                 // yes: only show the rows that were saved before

    prepare $pBase@Name: "people"
    call Db.TableAdd(base, temp, work, index, focus counter, slot, value, unit, item, admin)
    goto_flag not_carry Failed
    prepare $base@Table: 0, $temp@Type: 5, $work@Size: 30, $pSlot@Name: "name"       // column 0: text of up to 30 characters
    call Db.ColAdd(admin, base, counter, index, item, slot, temp, unit, value, work)
    prepare $base@Table: 0, $temp@Type: 2, $work@Size: 0, $pSlot@Name: "age"          // column 1: number without decimals
    call Db.ColAdd(admin, base, counter, index, item, slot, temp, unit, value, work)

    prepare $pBase@Name: "Anna", $work@Age: 34
    call Add(base, temp, work, index, counter, slot, value, unit, item, admin, xmm2, xmm3)
    prepare $pBase@Name: "Ben", $work@Age: 28
    call Add(base, temp, work, index, counter, slot, value, unit, item, admin, xmm2, xmm3)
    prepare $pBase@Name: "Clara", $work@Age: 41
    call Add(base, temp, work, index, counter, slot, value, unit, item, admin, xmm2, xmm3)

    // walk through the rows of table 0 (owner 1): Next puts each row into the cells and leaves the place to continue with
    // in Db.dbPub64.Cursor; it goes into $work again at the end of the loop (the register is changed by the calls)
    ->More
    $work@From: 0
    ->Again->
        prepare $base@Table: 0, $temp@Owner: 1, $work@From
        call Db.Next(base, temp, work, index, focus counter, slot, value, unit, item, admin)
        goto_flag not_carry Done

        prepare $base@Col: 0
        call Db.GetText(base, focus counter)
        prepare $base@Name: $counter
        call Basic.Print(keep base, item, admin)
        prepare $base@Char: 32
        call Basic.PrintChar(keep base, item, admin)
        prepare $base@Col: 1
        call Db.GetInt(base, focus counter, value, unit)
        prepare $base@Number: $counter
        call Basic.PrintInt(keep base, item, admin)
        prepare $base@Char: 10
        call Basic.PrintChar(keep base, item, admin)
        $work@From: Db.dbPub64.Cursor
        goto Again↑

    ->Done
    exit

    ->Failed
    prepare $pBase@Text: "failed\n"
    call Basic.Print(keep base, item, admin)
}
```

Output (also on the second run, from the file): `Anna 34`, `Ben 28`, `Clara 41`. The example creates `data.db` in the current folder.

## Use in a program (change, delete, export)

An address list, a shop, a user table: rows are loaded, changed and written back. `Load` brings row 2 into the cells, `SetInt` changes one cell, `Replace` writes it back;
`Delete` removes row 1; `CsvExport` writes the table for a spreadsheet; `Compact` drops the old versions from the file. Run it after the example above.

```
ibyt_regcheck
import <Basic.ibyt>
import <Sys.ibyt>
import <String.ibyt>
import <Db.ibyt>

// Birthday for Ben (row 2), delete Anna (row 1), write everything as CSV
Start{
    call Db.Open(base, temp, work, index, counter, slot, value, unit, item, admin)
    goto_flag not_carry Failed

    prepare $base@Id: 2
    call Db.Load(base, temp, work, index, counter, slot, value, unit, item, admin)       // row 2 is in the cells now
    goto_flag not_carry Failed
    prepare $base@Col: 1, $temp@Value: 29                // Ben is one year older
    call Db.SetInt(base, temp)
    prepare $base@Id: 2
    call Db.Replace(base, temp, work, index, counter, slot, value, unit, item, admin)
    goto_flag not_carry Failed

    prepare $base@Id: 1
    call Db.Delete(base, temp, work, index, counter, slot, value, unit, item, admin)
    goto_flag not_carry Failed

    prepare $base@Table: 0, $pTemp@Path: "people.csv"
    call Db.CsvExport(base, temp, work, index, counter, slot, value, unit, item, admin)
    goto_flag not_carry Failed

    call Db.Compact(base, temp, work, index, counter, slot, value, unit, item, admin)    // throw away the old versions in the file
    exit

    ->Failed
    prepare $pBase@Text: "failed\n"
    call Basic.Print(keep base, item, admin)
}
```

Result: `people.csv` holds `"name";"age"`, `"Clara";41`, `"Ben";29` (a text is in quotes, `;` separates).

## Pitfall

Every call changes (almost) all registers: park what you need in a free xmm register (`$xmm2: $base`, see `Add` in the example) and fetch it back with `$base: $xmm2`; RAM is only for data that has to stay in memory. After `Open` check whether the table exists (`TableInfo`) before you add it again, otherwise
every start adds a new table. A text longer than the column is cut silently. Do not call `Compact` in a busy loop: it rewrites the whole file.
