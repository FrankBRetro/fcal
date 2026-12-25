; SpIDE form
form event "Event" dialog 408 304 modal
label l1 16 12 56 16 "What:"
edit what 80 12 312 16 "" max=59
label l2 16 36 56 16 "Where:"
edit where 80 36 216 16 "" max=39
button address 304 36 88 16 "Address" click=on_event_address
label l3 16 62 56 16 "Day:"
date day 80 60 136 20 ""
check all 232 62 96 16 "All day" click=on_event_all
spin days 328 62 64 16 "1 99 1"
label l4 16 90 56 16 "From:"
edit from 80 90 48 16 "" max=5
label l5 144 90 24 16 "to"
edit to 168 90 48 16 "" max=5
label l6 328 84 64 16 "days"
label l7 16 118 56 16 "Again:"
combo again 80 118 136 16 "Never\nEvery day\nEvery week\nEvery month\nEvery year" click=on_event_again change=on_event_again
label l8 232 118 88 16 "each"
spin each 328 118 64 16 "1 99 1"
label l9 16 144 56 16 "Until:"
edit until 80 144 88 16 "" max=10
label l10 184 144 208 16 "a day, or empty: for ever"
label l11 16 170 56 16 "Remind:"
combo alarm 80 170 136 16 "No\nAt the time\n5 minutes\n15 minutes\n30 minutes\n1 hour\n2 hours\n1 day\n2 days\n1 week"
label l12 232 170 48 16 "Kind:"
combo kind 280 170 112 16 "Personal\nWork\nBirthday\nHoliday\nTravel\nHealth\nSchool\nOther"
label l13 16 198 56 16 "Notes:"
edit note1 80 198 312 16 "" max=78
edit note2 80 218 312 16 "" max=78
button ok 64 264 80 16 "OK" default click=on_event_ok
button delete 160 264 88 16 "Delete" click=on_event_delete
button cancel 264 264 80 16 "Cancel" cancel
