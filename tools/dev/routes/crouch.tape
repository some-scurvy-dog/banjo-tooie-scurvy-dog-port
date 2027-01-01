wait title_wait 25000
hold open_files 1000 START
release settle_files 6000
wait file_ready 8000
hold choose_save1 1000 A
release load_settle 6000
await_ready village 15000
press crouch 30 Z
press hold_crouch 8 Z
press release_button 50 Z
neutral end_shot 96
checkpoint end 1000
