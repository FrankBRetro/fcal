; SpIDE form
form month "FCal" window 480 272 sizable remember close=on_month_close drop=on_drop key=on_view_key
toolbar bar 0 0 480 24 "Today\n<\n>\n-\nWeek\nAgenda\nTasks\n-\nNew event\nFind" across=stretch click=on_bar
date days 0 24 480 228 "" across=stretch down=stretch click=on_day_open change=on_day drop=on_drop
label line 8 254 464 16 "" across=stretch down=bottom
