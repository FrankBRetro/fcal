; SpIDE form
form task "Task" dialog 376 200 modal
label l1 16 16 56 16 "Task:"
edit what 80 16 280 16 "" max=59
label l2 16 44 56 16 "Until:"
edit until 80 44 88 16 "" max=10
label l3 184 44 176 16 "a day, or empty"
label l4 16 72 80 16 "Priority:"
combo prio 96 72 120 16 "High\nNormal\nLow"
check done 232 72 96 16 "Done"
label l5 16 100 56 16 "Notes:"
edit note1 80 100 280 16 "" max=78
edit note2 80 120 280 16 "" max=78
button ok 88 160 88 16 "OK" default click=on_task_ok
button cancel 200 160 88 16 "Cancel" cancel
