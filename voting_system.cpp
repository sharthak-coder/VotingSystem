// ============================================================
//  Online Voting System - C++ Core Engine Implementation
// ============================================================

#include "voting_system.h"

// ============================================================
//  Election Serialization / Deserialization
// ============================================================

string Election::serialize() const {
    string out = "ELECTION:" + electionId + "|" + title + "|" + description
                 + "|" + getStatusString() + "\n";
    for (const auto& c : candidates)
        out += "CANDIDATE:" + c.serialize() + "\n";
    for (const auto& kv : voteRecord)
        out += "VOTE:" + kv.first + "|" + kv.second + "\n";
    return out;
}

Election Election::deserialize(const string& block) {
    Election e;
    stringstream ss(block);
    string line;
    while (getline(ss, line)) {
        if (line.substr(0, 9) == "ELECTION:") {
            stringstream ls(line.substr(9));
            string id, t, d, s;
            getline(ls, id, '|'); getline(ls, t, '|');
            getline(ls, d, '|'); getline(ls, s, '|');
            e.electionId   = id;
            e.title        = t;
            e.description  = d;
            if (s == "active")   e.status = ElectionStatus::ACTIVE;
            else if (s == "closed") e.status = ElectionStatus::CLOSED;
            else                  e.status = ElectionStatus::UPCOMING;
        } else if (line.substr(0, 10) == "CANDIDATE:") {
            e.candidates.push_back(Candidate::deserialize(line.substr(10)));
        } else if (line.substr(0, 5) == "VOTE:") {
            stringstream vs(line.substr(5));
            string vid, cid;
            getline(vs, vid, '|'); getline(vs, cid, '|');
            e.voteRecord[vid] = cid;
        }
    }
    return e;
}

// ============================================================
//  VotingEngine – Load / Save
// ============================================================

void VotingEngine::loadAll() {
    // Create data dir if needed (C++17 would use filesystem, we use system())
    system("mkdir -p data");

    voterStore.load([](const string& s) { return Voter::deserializeVoter(s); });
    adminStore.load([](const string& s) { return Admin::deserializeAdmin(s); });
    electionStore.load([](const string& s) { return Election::deserialize(s); });

    // Seed default admin if none exists
    if (adminStore.getAll().empty()) {
        Admin defaultAdmin("admin001", "admin", "admin123");
        adminStore.add(defaultAdmin);
        saveAll();
        log("Default admin account created.");
    }
}

void VotingEngine::saveAll() {
    voterStore.save([](const Voter& v) { return v.serialize(); });
    adminStore.save([](const Admin& a) { return a.serialize(); });
    electionStore.save([](const Election& e) { return e.serialize(); });
}

// ============================================================
//  Auth: Register Voter
// ============================================================

string VotingEngine::registerVoter(const string& username, const string& password) {
    try {
        if (username.empty() || password.empty())
            throw InvalidInputException("Username and password cannot be empty.");
        if (password.size() < 4)
            throw InvalidInputException("Password must be at least 4 characters.");

        // Check duplicate username
        for (const auto& v : voterStore.getAll())
            if (v.getUsername() == username)
                throw InvalidInputException("Username '" + username + "' already exists.");
        for (const auto& a : adminStore.getAll())
            if (a.getUsername() == username)
                throw InvalidInputException("Username '" + username + "' already exists.");

        string uid = "voter_" + to_string(time(nullptr)) + "_" + to_string(rand() % 1000);
        Voter newVoter(uid, username, password);
        voterStore.add(newVoter);
        saveAll();
        log("Voter registered: " + username);
        return R"({"success":true,"userId":")" + uid + R"(","role":"voter","username":")" + username + R"("})";
    } catch (const VotingException& e) {
        return R"({"success":false,"error":")" + string(e.what()) + R"("})";
    }
}

// ============================================================
//  Auth: Login
// ============================================================

string VotingEngine::loginUser(const string& username, const string& password, string& role) {
    try {
        if (username.empty() || password.empty())
            throw InvalidInputException("Credentials cannot be empty.");

        // Check voters
        for (const auto& v : voterStore.getAll()) {
            if (v.getUsername() == username && v.verifyPassword(password)) {
                role = "voter";
                log("Login: voter '" + username + "'");
                return R"({"success":true,"userId":")" + v.getUserId()
                     + R"(","role":"voter","username":")" + username + R"("})";
            }
        }
        // Check admins
        for (const auto& a : adminStore.getAll()) {
            if (a.getUsername() == username && a.verifyPassword(password)) {
                role = "admin";
                log("Login: admin '" + username + "'");
                return R"({"success":true,"userId":")" + a.getUserId()
                     + R"(","role":"admin","username":")" + username + R"("})";
            }
        }
        throw VotingException("Invalid username or password.");
    } catch (const VotingException& e) {
        return R"({"success":false,"error":")" + string(e.what()) + R"("})";
    }
}

// ============================================================
//  Voter: Cast Vote
// ============================================================

string VotingEngine::castVote(const string& voterId, const string& electionId, const string& candidateId) {
    try {
        auto& elections = electionStore.getAll();
        auto it = find_if(elections.begin(), elections.end(),
            [&](const Election& e){ return e.getElectionId() == electionId; });
        if (it == elections.end())
            throw ElectionNotFoundException(electionId);

        it->castVote(voterId, candidateId); // Throws on duplicate or inactive

        // Update voter's voted-elections record
        auto& voters = voterStore.getAll();
        auto vit = find_if(voters.begin(), voters.end(),
            [&](const Voter& v){ return v.getUserId() == voterId; });
        if (vit != voters.end())
            vit->recordVote(electionId);

        saveAll();
        log("Vote cast by '" + voterId + "' in election '" + electionId + "' for '" + candidateId + "'");
        return R"({"success":true,"message":"Vote cast successfully!"})";
    } catch (const DuplicateVoteException& e) {
        return R"({"success":false,"error":"You have already voted in this election."})";
    } catch (const VotingException& e) {
        return R"({"success":false,"error":")" + string(e.what()) + R"("})";
    }
}

// ============================================================
//  Voter: Get Elections (JSON)
// ============================================================

string VotingEngine::getElectionsJSON() {
    const auto& elections = electionStore.getAll();
    string json = "[";
    bool first = true;
    for (const auto& e : elections) {
        if (!first) json += ",";
        first = false;
        json += R"({"id":")" + e.getElectionId()
              + R"(","title":")" + e.getTitle()
              + R"(","description":")" + e.getDescription()
              + R"(","status":")" + e.getStatusString()
              + R"(","candidateCount":)" + to_string(e.getCandidates().size())
              + R"(,"totalVotes":)" + to_string(e.getTotalVotes())
              + "}";
    }
    json += "]";
    return json;
}

string VotingEngine::getElectionDetailJSON(const string& electionId) {
    const auto& elections = electionStore.getAll();
    auto it = find_if(elections.begin(), elections.end(),
        [&](const Election& e){ return e.getElectionId() == electionId; });
    if (it == elections.end())
        return R"({"success":false,"error":"Election not found."})";

    string json = R"({"success":true,"election":{"id":")" + it->getElectionId()
                + R"(","title":")" + it->getTitle()
                + R"(","description":")" + it->getDescription()
                + R"(","status":")" + it->getStatusString()
                + R"(","candidates":[)";
    bool first = true;
    for (const auto& c : it->getCandidates()) {
        if (!first) json += ",";
        first = false;
        json += R"({"id":")" + c.getCandidateId()
              + R"(","name":")" + c.getName()
              + R"(","party":")" + c.getParty() + R"("})";
    }
    json += "]}}";
    return json;
}

string VotingEngine::getResultsJSON(const string& electionId) {
    const auto& elections = electionStore.getAll();
    auto it = find_if(elections.begin(), elections.end(),
        [&](const Election& e){ return e.getElectionId() == electionId; });
    if (it == elections.end())
        return R"({"success":false,"error":"Election not found."})";

    auto results = it->getResults();  // Template-based sorted results
    int total = it->getTotalVotes();

    string json = R"({"success":true,"title":")" + it->getTitle()
                + R"(","status":")" + it->getStatusString()
                + R"(","totalVotes":)" + to_string(total)
                + R"(,"results":[)";
    bool first = true;
    for (const auto& r : results) {
        if (!first) json += ",";
        first = false;
        double pct = total > 0 ? (double)r.value / total * 100.0 : 0.0;
        json += R"({"name":")" + r.key
              + R"(","votes":)" + to_string(r.value)
              + R"(,"percentage":)" + to_string((int)pct) + "}";
    }
    json += "]}";
    return json;
}

bool VotingEngine::hasVoterVoted(const string& voterId, const string& electionId) {
    const auto& elections = electionStore.getAll();
    auto it = find_if(elections.begin(), elections.end(),
        [&](const Election& e){ return e.getElectionId() == electionId; });
    if (it == elections.end()) return false;
    return it->hasVoterVoted(voterId);
}

// ============================================================
//  Admin: Create Election
// ============================================================

string VotingEngine::createElection(const string& adminId, const string& title, const string& desc) {
    try {
        if (title.empty())
            throw InvalidInputException("Election title cannot be empty.");

        // Verify admin
        const auto& admins = adminStore.getAll();
        auto ait = find_if(admins.begin(), admins.end(),
            [&](const Admin& a){ return a.getUserId() == adminId; });
        if (ait == admins.end())
            throw UnauthorizedException("createElection");

        string eid = "elec_" + to_string(time(nullptr)) + "_" + to_string(rand() % 1000);
        Election newElec(eid, title, desc);
        electionStore.add(newElec);
        saveAll();
        log("Election created by admin '" + adminId + "': " + title);
        return R"({"success":true,"electionId":")" + eid + R"(","message":"Election created."})";
    } catch (const VotingException& e) {
        return R"({"success":false,"error":")" + string(e.what()) + R"("})";
    }
}

// ============================================================
//  Admin: Add Candidate
// ============================================================

string VotingEngine::addCandidate(const string& adminId, const string& electionId,
                                   const string& name, const string& party) {
    try {
        if (name.empty())
            throw InvalidInputException("Candidate name cannot be empty.");

        auto& elections = electionStore.getAll();
        auto it = find_if(elections.begin(), elections.end(),
            [&](const Election& e){ return e.getElectionId() == electionId; });
        if (it == elections.end())
            throw ElectionNotFoundException(electionId);

        string cid = "cand_" + to_string(time(nullptr)) + "_" + to_string(rand() % 9999);
        Candidate c(cid, name, party, electionId);
        it->addCandidate(c);
        saveAll();
        log("Candidate '" + name + "' added to election '" + electionId + "' by '" + adminId + "'");
        return R"({"success":true,"candidateId":")" + cid + R"(","message":"Candidate added."})";
    } catch (const VotingException& e) {
        return R"({"success":false,"error":")" + string(e.what()) + R"("})";
    }
}

// ============================================================
//  Admin: Remove Candidate
// ============================================================

string VotingEngine::removeCandidate(const string& adminId, const string& electionId, const string& cid) {
    try {
        auto& elections = electionStore.getAll();
        auto it = find_if(elections.begin(), elections.end(),
            [&](const Election& e){ return e.getElectionId() == electionId; });
        if (it == elections.end())
            throw ElectionNotFoundException(electionId);

        if (!it->removeCandidate(cid))
            throw InvalidInputException("Candidate '" + cid + "' not found.");
        saveAll();
        log("Candidate '" + cid + "' removed from election '" + electionId + "'");
        return R"({"success":true,"message":"Candidate removed."})";
    } catch (const VotingException& e) {
        return R"({"success":false,"error":")" + string(e.what()) + R"("})";
    }
}

// ============================================================
//  Admin: Set Election Status
// ============================================================

string VotingEngine::setElectionStatus(const string& adminId, const string& electionId,
                                        const string& status) {
    try {
        auto& elections = electionStore.getAll();
        auto it = find_if(elections.begin(), elections.end(),
            [&](const Election& e){ return e.getElectionId() == electionId; });
        if (it == elections.end())
            throw ElectionNotFoundException(electionId);

        ElectionStatus newStatus;
        if      (status == "active")   newStatus = ElectionStatus::ACTIVE;
        else if (status == "closed")   newStatus = ElectionStatus::CLOSED;
        else if (status == "upcoming") newStatus = ElectionStatus::UPCOMING;
        else    throw InvalidInputException("Status must be: upcoming | active | closed");

        it->setStatus(newStatus);
        saveAll();
        log("Election '" + electionId + "' status set to '" + status + "' by '" + adminId + "'");
        return R"({"success":true,"message":"Election status updated to )" + status + R"(."})";
    } catch (const VotingException& e) {
        return R"({"success":false,"error":")" + string(e.what()) + R"("})";
    }
}

// ============================================================
//  Admin: Audit Log (STL list iteration)
// ============================================================

string VotingEngine::getAuditLogJSON() {
    string json = "[";
    bool first = true;
    for (const auto& entry : auditLog) {
        if (!first) json += ",";
        first = false;
        // Escape quotes
        string safe = entry;
        for (auto& c : safe) if (c == '"') c = '\'';
        json += "\"" + safe + "\"";
    }
    json += "]";
    return json;
}

string VotingEngine::getDashboardJSON() {
    const auto& elections = electionStore.getAll();
    const auto& voters    = voterStore.getAll();
    int active  = (int)count_if(elections.begin(), elections.end(),
        [](const Election& e){ return e.getStatus() == ElectionStatus::ACTIVE; });
    int total   = (int)elections.size();
    int totalVoters = (int)voters.size();
    int totalVotesCast = 0;
    for (const auto& e : elections)
        totalVotesCast += e.getTotalVotes();

    return R"({"totalElections":)" + to_string(total)
         + R"(,"activeElections":)" + to_string(active)
         + R"(,"totalVoters":)" + to_string(totalVoters)
         + R"(,"totalVotesCast":)" + to_string(totalVotesCast)
         + R"(,"elections":)" + getElectionsJSON()
         + "}";
}
