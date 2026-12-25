; SpIDE form
form remind "Reminder" window 320 112 frame=title,close done=on_remind_done
label what 16 12 288 16 ""
label when 16 32 288 16 ""
label where 16 52 288 16 ""
button ok 32 84 112 16 "OK" default close
button later 176 84 112 16 "In 5 minutes" click=on_remind_later
