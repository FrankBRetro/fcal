; SpIDE form
form week "Week" window 560 240 sizable remember drop=on_drop
toolbar bar 0 0 560 24 "=LEFT.IMG ~The week before\n=RIGHT.IMG ~The next week\n=TODAY.IMG ~This week\n-\n=EVENT.IMG ~New event" across=stretch click=on_week_bar
grid hours 0 24 560 216 "25 7 8" bar across=stretch down=stretch click=on_week_open change=on_week_cell drop=on_drop
