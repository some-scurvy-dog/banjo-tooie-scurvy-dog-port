wait title_wait 25000
hold open_files 1000 START
release settle_files 6000
wait file_ready 8000
hold choose_save1 1000 A
release load_settle 6000
await_ready village 15000
press forward 48 STICK_Y=50
neutral brake 60
press turn 30 STICK_X=50
neutral stop 72
checkpoint end 1000
