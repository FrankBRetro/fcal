; SpIDE form
form week "Week" window 560 240 sizable remember drop=on_drop
toolbar bar 0 0 560 24 "<\n>\nThis week\n-\nNew event" across=stretch click=on_week_bar
grid hours 0 24 560 216 "25 7 8" bar across=stretch down=stretch click=on_week_open change=on_week_cell drop=on_drop
