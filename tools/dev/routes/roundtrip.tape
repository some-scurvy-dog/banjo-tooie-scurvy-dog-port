wait title_wait 25000
hold open_files 1000 START
release settle_files 6000
wait file_ready 8000
hold choose_save1 1000 A
release load_settle 6000
await_ready village 15000
press back 150 STICK_Y=-100
neutral arrival 220
press return 150 STICK_Y=-100
neutral settle 260
press forward 28 STICK_Y=65
neutral stop 100
checkpoint end 1000
