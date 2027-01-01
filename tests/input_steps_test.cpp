#include "input.hpp"
#include <iostream>

namespace {
using namespace baseline::input;

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

Player script(const std::string& text) {
    std::istringstream stream(text);
    return Player(parse(stream));
}

void check_transition(const Events& events, std::string_view previous, uint64_t reads, std::string_view next) {
    const auto& delivered = events.records[0];
    const auto& entered = events.records[1];
    require(events.count == 2 && delivered.kind == Receipt::Delivered &&
            delivered.step->name == previous && delivered.reads == reads &&
            entered.kind == Receipt::StepEntry && entered.step->name == next &&
            entered.index == delivered.index + 1, "wrong transition or read total");
}

void check_abort(const Events& events, std::string_view reason, uint64_t reads) {
    const auto& result = events.records[0];
    require(events.count == 1 && result.kind == Receipt::Finish && result.reason &&
            result.reason == reason && result.reads == reads && !completed(result),
            "wrong abort receipt");
}

void read_count_steps() {
    auto player = script("await_ready start 100\npress jump 1 A\nneutral release 1\n"
                         "press run 3 Z,C_LEFT,STICK_UP\ncheckpoint end 5\n");
    Events start;
    require(!player.read(10, false, &start, true).nonneutral() && start.count == 2 &&
            start.records[0].kind == Receipt::Start && start.records[1].kind == Receipt::StepEntry,
            "already-ready entry skipped the neutral read");
    Events jump;
    require(player.read(10, false, &jump).buttons == 0x8000 && player.current_step()->read_count == 1 &&
            player.current_step()->ms == 0, "single A read missing");
    check_transition(jump, "start", 1, "jump");
    Events release;
    require(!player.read(10, false, &release).nonneutral(), "single release missing");
    check_transition(release, "jump", 1, "release");
    Events run;
    auto first = player.read(10, false, &run);
    require(first.buttons == 0x2002 && first.y == 1 && first.x == 0, "chord mapping changed");
    check_transition(run, "release", 1, "run");
    player.publish({}, false, false, 15000);
    require(player.read(15000).buttons == 0x2002 && !player.read(15000, true).nonneutral() &&
            player.read(15001).buttons == 0x2002, "elapsed time, publish or quit counted a read");
    Events checkpoint;
    require(!player.read(15002, false, &checkpoint).nonneutral(), "extra press delivered");
    check_transition(checkpoint, "run", 3, "end");
    player.read(15007);
    require(!player.finished(), "checkpoint skipped its second read");
    Events end;
    player.read(15007, false, &end);
    require(end.count == 2 && end.records[0].reads == 2 && completed(end.records[1]) &&
            !player.current_step() && !player.delivers_physical(), "missing completion or neutral latch");
    player.publish({}, false, false, 15008);
    require(player.delivers_physical(), "neutral publication failed to release latch");
}

void unfocused_script() {
    for (bool quit : {false, true}) {
        auto player = script("press hold 3 A\ncheckpoint end 1\n");
        player.publish({}, false, false, 0, false);
        require(player.read(1).buttons == 0x8000 && !player.delivers_physical(),
                "script needs no borrowed window focus");
        Events stop;
        player.publish({}, !quit, quit, 2, false, &stop);
        check_abort(stop, quit ? "abort=quit" : "abort=physical-input", 1);
        require(!player.read(3).nonneutral() && !player.delivers_physical(),
                "unfocused interrupted script leaked input");
    }
}

void bounded_wait() {
    const char* tape = "await_ready setup 20\npress jump 1 A\ncheckpoint done 1\n";
    auto delayed = script(tape);
    delayed.read(100);
    delayed.read(110);
    require(!delayed.read(119, false, nullptr, true).nonneutral(), "action leaked into ready sample");
    Events action;
    require(delayed.read(121, false, &action).buttons == 0x8000, "timely readiness was lost");
    check_transition(action, "setup", 3, "jump");

    for (bool via_publish : {false, true}) {
        auto timeout = script(tape);
        timeout.read(100);
        timeout.read(119);
        Events events;
        if (via_publish) {
            timeout.publish({}, false, false, 120, true, &events);
        } else {
            timeout.read(120, false, &events, true);
        }
        check_abort(events, "abort=ready-timeout", 2);
        require(!timeout.read(121).nonneutral() && timeout.finished(), "timeout delivered action");
    }
}

void interrupted_action() {
    auto player = script("press hold 3 A\ncheckpoint done 1\n");
    player.read(0);
    player.read(1);
    Events cap;
    player.publish({}, false, false, 30000, true, &cap);
    check_abort(cap, "abort=step-cap", 2);

    auto interrupted = script("neutral rest 1\npress jump 1 A\ncheckpoint done 1\n");
    interrupted.read(0);
    Events physical;
    interrupted.publish({0x4000, 0, 0}, true, false, 1, true, &physical);
    check_abort(physical, "abort=physical-input", 1);
    require(!interrupted.read(2).nonneutral(), "physical input leaked after abort");
}

void timed_prefix() {
    auto player = script("hold select 10 START\nrelease settle 1\nwait load 1\n"
                         "await_ready gate 20\nneutral idle 1\ncheckpoint done 1\n");
    require(player.read(0).buttons == 0x1000 && player.read(9).buttons == 0x1000,
            "timed hold ended early");
    require(!player.read(10).nonneutral(), "release failed");
    player.read(11);
    player.read(12);
    player.read(13, false, nullptr, true);
    player.read(14);
    player.read(15, false, nullptr, true);
    Events idle;
    player.read(16, false, &idle);
    check_transition(idle, "gate", 2, "idle");
}

void stick_percentages() {
    auto player = script("press walk 2 STICK_Y=50\npress diagonal 1 Z,STICK_X=-50,STICK_Y=+50\n"
                         "hold sideways 5 STICK_RIGHT,STICK_Y=-50\ncheckpoint done 1\n");
    const auto walk = player.read(0);
    require(walk.x == 0 && walk.y == 0.5f && !walk.buttons && player.read(1).y == 0.5f,
            "half stick failed to persist across reads");
    const auto diagonal = player.read(2);
    require(diagonal.x == -0.5f && diagonal.y == 0.5f && diagonal.buttons == 0x2000,
            "signed percentages changed chord buttons or axes");
    const auto side = player.read(3);
    require(side.x == 1 && side.y == -0.5f, "named and numeric independent axes failed");
    const auto endpoint = chord("STICK_X=-100,STICK_Y=100");
    const auto named = chord("STICK_LEFT,STICK_UP");
    require(endpoint.x == named.x && endpoint.y == named.y && named.x == -1 && named.y == 1,
            "percentage endpoints differ from named directions");
    const auto zero = chord("A,STICK_X=0,STICK_Y=1");
    require(zero.buttons == 0x8000 && zero.x == 0 && zero.y == 0.01f, "percentage lost precision");
}

void camera_reads() {
    Player pad;
    pad.publish({0x8004, 0, 0, 0.5f, -0.75f, 0x8000, true, 9}, true, false, 1, true, nullptr, true);
    require(!pad.camera_read().available, "camera before a read");
    pad.read(2);
    pad.publish({0, 0, 0, -1, 0}, true, false, 3, true, nullptr, true);
    require(pad.camera_read().available && pad.camera_read().x == 0.5f && pad.camera_read().y == -0.75f &&
            pad.camera_read().independent_buttons == 0x8000 && pad.camera_read().sensitivity == 9,
            "later publication replaced retained camera sample");
    pad.read(4);
    require(pad.camera_read().x == -1 && pad.camera_read().y == 0 && pad.camera_read().sensitivity == 3,
            "new read used old sample");
    pad.publish({}, false, false, 5);
    require(!pad.camera_read().available && pad.camera_read().reserve_stick, "disconnect changed retained buttons");
    pad.read(5);
    require(!pad.camera_read().reserve_stick, "new disconnected read retained camera");
    pad.publish({}, false, false, 6, true, nullptr, true);
    pad.read(7);
    require(pad.camera_read().available && !pad.camera_read().x, "neutral disabled camera");
    pad.read(8, true);
    require(!pad.camera_read().available, "camera on quit");
    auto ordinary = script("press left 1 C_LEFT,STICK_RIGHT\ncheckpoint end 1\n");
    require(!ordinary.camera_script(), "left stick or C buttons enabled camera");
    auto player = script("await_ready setup 30\npress pan 2 RIGHT_X=-100\n"
                         "press both 1 Z,STICK_X=50,STICK_DOWN,RIGHT_X=+33,RIGHT_Y=100\n"
                         "press tilt 1 RIGHT_Y=-1\nneutral rest 1\ncheckpoint end 1\n");
    require(player.camera_script() && !player.read(0, false, nullptr, true).nonneutral(),
            "camera plan did not start neutral");
    for (unsigned i = 0; i < 2; ++i) {
        const auto pan = player.read(1 + i);
        require(pan.nonneutral() && pan.rx == -1 && pan.ry == 0 &&
                pan.buttons == 0 && pan.x == 0 && pan.y == 0, "camera pan changed N64 input");
    }
    Events entered;
    const auto both = player.read(3, false, &entered);
    check_transition(entered, "pan", 2, "both");
    require(both.buttons == 0x2000 && both.x == .5f && both.y == -1 &&
            both.rx == .33f && both.ry == 1, "independent sticks lost values");
    const auto tilt = player.read(4);
    require(tilt.rx == 0 && tilt.ry == -.01f && !tilt.buttons && !tilt.x && !tilt.y,
            "previous axes leaked into tilt");
    require(!player.read(5).nonneutral() && player.camera_script() &&
            player.current_step()->kind == "neutral", "camera was not released on a neutral read");
    player.read(6);
    player.read(7);
    require(!player.read(8).nonneutral() && !player.current_step(), "camera survived completion");
    auto interrupted = script("press pan 3 RIGHT_Y=60\ncheckpoint end 1\n");
    interrupted.read(0);
    require(interrupted.camera_read().available && interrupted.camera_read().y == 0.6f, "script sample");
    interrupted.publish({}, true, false, 1);
    require(!interrupted.camera_read().available, "aborted camera still available");
    require(!interrupted.read(2).nonneutral() && !interrupted.current_step(), "camera survived abort");
}

void invalid_scripts() {
    for (const char* row : {"press p 0 A", "press p 1", "press p 1 A,A", "neutral n 30001",
                            "neutral n 1 A", "neutral n -1", "await_ready w 0", "await_ready w 10 A",
                            "await_ready w 1\npress w 2 B", "checkpoint end 1\nneutral n 1",
                            "press p 1 STICK_X=", "press p 1 STICK_Y=-", "press p 1 STICK_Y=++1",
                            "press p 1 STICK_X=50%", "press p 1 STICK_X=0.5", "press p 1 STICK_Y=101",
                            "hold p 1 STICK_X=-101", "press p 1 STICK_Y=0", "press p 1 STICK_Y=1e1",
                            "press p 1 STICK_X=0,STICK_X=50", "press p 1 STICK_Y=50,STICK_Y=-50",
                            "hold p 1 STICK_UP,STICK_Y=100", "press p 1 STICK_X=-50,STICK_RIGHT",
                            "hold p 1 RIGHT_X=10", "hold p 1 A,RIGHT_Y=0", "press p 1 RIGHT_Y=101",
                            "press p 1 RIGHT_X=-101", "press p 1 RIGHT_X=1.5", "press p 1 RIGHT_Y=+",
                            "press p 1 RIGHT_X=0,RIGHT_Y=0", "press p 1 RIGHT_X=1,RIGHT_X=2",
                            "press p 1 RIGHT_Y=0,RIGHT_Y=1", "neutral n 1 RIGHT_X=1",
                            "press p 1 A,STICK_LEFT,STICK_RIGHT"}) {
        try {
            script(std::string(row) + "\ncheckpoint done 1\n");
        } catch (const std::runtime_error&) {
            continue;
        }
        throw std::runtime_error(std::string("accepted invalid script: ") + row);
    }
}
}

int main() {
    try {
        read_count_steps();
        unfocused_script();
        bounded_wait();
        interrupted_action();
        timed_prefix();
        stick_percentages();
        camera_reads();
        invalid_scripts();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
