// ============================================================
//  Online Voting System - C++ CLI Interface (main.cpp)
//  This is invoked by Node.js bridge via child_process.exec()
//  Usage: ./voting_system <command> [args...]
// ============================================================

#include "voting_system.h"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << R"({"success":false,"error":"No command provided."})";
        return 1;
    }

    VotingEngine engine;
    string command = argv[1];

    try {
        // -------- AUTH --------
        if (command == "register" && argc == 4) {
            cout << engine.registerVoter(argv[2], argv[3]);
        }
        else if (command == "login" && argc == 4) {
            string role;
            cout << engine.loginUser(argv[2], argv[3], role);
        }

        // -------- ELECTIONS --------
        else if (command == "get_elections") {
            cout << engine.getElectionsJSON();
        }
        else if (command == "get_election" && argc == 3) {
            cout << engine.getElectionDetailJSON(argv[2]);
        }
        else if (command == "get_results" && argc == 3) {
            cout << engine.getResultsJSON(argv[2]);
        }
        else if (command == "has_voted" && argc == 4) {
            bool v = engine.hasVoterVoted(argv[2], argv[3]);
            cout << (v ? "true" : "false");
        }

        // -------- VOTING --------
        else if (command == "cast_vote" && argc == 5) {
            cout << engine.castVote(argv[2], argv[3], argv[4]);
        }

        // -------- ADMIN --------
        else if (command == "create_election" && argc == 5) {
            cout << engine.createElection(argv[2], argv[3], argv[4]);
        }
        else if (command == "add_candidate" && argc == 6) {
            cout << engine.addCandidate(argv[2], argv[3], argv[4], argv[5]);
        }
        else if (command == "remove_candidate" && argc == 5) {
            cout << engine.removeCandidate(argv[2], argv[3], argv[4]);
        }
        else if (command == "set_status" && argc == 5) {
            cout << engine.setElectionStatus(argv[2], argv[3], argv[4]);
        }
        else if (command == "audit_log") {
            cout << engine.getAuditLogJSON();
        }
        else if (command == "dashboard") {
            cout << engine.getDashboardJSON();
        }
        else {
            cout << R"({"success":false,"error":"Unknown command or wrong argument count."})";
            return 1;
        }
    }
    catch (const exception& ex) {
        cout << R"({"success":false,"error":")" << ex.what() << R"("})";
        return 1;
    }

    return 0;
}
