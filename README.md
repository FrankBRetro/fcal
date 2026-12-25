# FCal

A calendar for the Atari ST, STE, TT and Falcon: events, repeats, reminders and tasks. It runs in GEM windows under TOS, MultiTOS and the like, with 80 columns
or more, and was made with SpIDE, from the [spasm](https://github.com/FrankBRetro/spasm) project.

![FCal](docs/fcal.png)

- **Month**, **week**, **agenda** (the next eight weeks) and **tasks**, each in a window of its own. They come back where they were.
- A double click on a day or an hour makes an event there, or opens the one that is there.
- Events can last minutes or days, and come again every so many days, weeks, months or years, until a day or for ever. One of many can be deleted alone.
- **Reminders** from the time itself to a week before, with a sound, while FCal is running. Those of the last twelve hours come when it starts.
- **It keeps its calendar as an iCalendar file (`FCAL.ICS`)**, which telephones, Macs and PCs read and write. Umlauts and accents are translated.
- Changes are written at once.

## Files and other programs

*Open* takes another calendar; *Import* adds the entries of a file to this one, as does dropping the file on a window. What is there already is renewed, not
doubled. *Export* writes `.ICS`, or `.CSV` for spreadsheets; *Send to FSheet* opens the month that is shown as a table there.

*Copy* puts an event into the clipboard as `SCRAP.ICS` and as a text. *Paste* takes both: a text becomes a new event on the chosen day.

The button *Address...* in an event asks FContact for somebody's address, through STREX. *Theme...* chooses the colours and the look of the buttons, for all programs that were made with SpIDE.

## Scripts

STREX scripts reach FCal at `FCAL.1`. A day is `2026-12-24`, `24.12.2026` or `TODAY`; a time `14:30`.

| | |
|---|---|
| `SHOW day`, `VIEW MONTH\|WEEK\|AGENDA\|TASKS` | what is shown |
| `ADD day time minutes text` | a new event, and tells its number. For all day the time is `-`, and then comes how many days |
| `ADDTASK day text` | a task; `-` for no day |
| `LIST day [day]`, `FIND text` | number, day, time and text of each event |
| `TASKS`, `DONE number` | the tasks that are open; one is done |
| `GETEVENT number` | what, where, day, time, length, kind and notes, a line each |
| `SETEVENT number WHAT\|WHERE\|NOTE\|KIND\|AGAIN\|ALARM value` | changes it |
| `DELETE number`, `IMPORT path`, `EXPORT path` | |

and what every program with a port made with SpIDE knows: `GET`, `SET`, `CLICK`, `MENU`, `KEY`, `TYPE`, `FORMS`, `CONTROLS`, `ERROR`, `VERSION`, `QUIT`.

## Building

`make` in this folder, with the spasm project beside it (or `make SPASM=/where/it/is`). `FCAL.PRG` is for every Atari, `FCAL030.PRG` for a 68030 and up.
`make test` runs the tests on a simulated Atari. `FCAL.PRJ` opens in SpIDE on the Atari too.

## Known limits

Times in files that are given for Greenwich (with a `Z`) are taken as they are. Of repeats like "the second Tuesday", only the plain ones (every day, week, month
or year) are understood. **Tested in the simulator of the spasm project so far, not on an Atari.**

MIT licence, see LICENSE.
