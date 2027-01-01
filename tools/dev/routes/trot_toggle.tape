wait title_wait 25000
hold open_files 1000 START
release settle_files 6000
wait file_ready 8000
hold choose_save1 1000 A
release load_settle 6000
await_ready village 15000
press crouch 30 Z
press enter 16 Z,C_LEFT
neutral release 20
press travel 40 STICK_Y=50
neutral brake 45
press exit 10 Z
neutral stop 100
checkpoint end 1000
