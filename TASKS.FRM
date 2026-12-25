; SpIDE form
form tasks "Tasks" window 360 160 sizable remember drop=on_drop
toolbar bar 0 0 360 24 "New\nDone\nChange\nDelete\n-\nShow done!" across=stretch click=on_tasks_bar
table list 0 24 360 136 " :1\nTask:30\nUntil:10\nPriority:8" bar across=stretch down=stretch click=on_task_open
