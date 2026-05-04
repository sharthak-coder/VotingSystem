#ifndef VOTING_SYSTEM_H
#define VOTING_SYSTEM_H

// ============================================================
//  Online Voting System - C++ Core Engine
//  Demonstrates: OOP, Inheritance, Polymorphism, Templates, STL
// ============================================================

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <list>
#include <algorithm>
#include <stdexcept>
#include <fstream>
#include <sstream>
#include <ctime>
#include <iomanip>
#include <functional>

using namespace std;

// ============================================================
// UNIT 4 – Custom Exception Classes (Exception Handling)
// ============================================================

class VotingException : public runtime_error {
public:
    explicit VotingException(const string& msg) : runtime_error(msg) {}
};

class DuplicateVoteException : public VotingException {
public:
    explicit DuplicateVoteException(const string& voter)
        : VotingException("Duplicate vote: voter '" + voter + "' has already voted.") {}
};

class ElectionNotFoundException : public VotingException {
public:
    explicit ElectionNotFoundException(const string& id)
        : VotingException("Election not found: '" + id + "'") {}
};

class UnauthorizedException : public VotingException {
public:
    explicit UnauthorizedException(const string& action)
        : VotingException("Unauthorized action: '" + action + "'") {}
};

class InvalidInputException : public VotingException {
public:
    explicit InvalidInputException(const string& detail)
        : VotingException("Invalid input: " + detail) {}
};

// ============================================================
// UNIT 4 – Generic Template: Result Pair
// ============================================================

template <typename K, typename V>
struct ResultPair {
    K key;
    V value;
    ResultPair(K k, V v) : key(k), value(v) {}
    bool operator<(const ResultPair& other) const { return value < other.value; }
};

// ============================================================
// UNIT 4 – Function Template: find and display
// ============================================================

template <typename Container, typename Predicate>
typename Container::const_iterator findItem(const Container& c, Predicate pred) {
    return find_if(c.begin(), c.end(), pred);
}

// ============================================================
// UNIT 1 – Candidate Class (Encapsulation)
// ============================================================

class Candidate {
private:
    string candidateId;
    string name;
    string party;
    string electionId;
    int voteCount;

public:
    // Default Constructor
    Candidate() : candidateId(""), name("Unknown"), party("Independent"),
                  electionId(""), voteCount(0) {}

    // Parameterized Constructor
    Candidate(const string& id, const string& n, const string& p, const string& eid)
        : candidateId(id), name(n), party(p), electionId(eid), voteCount(0) {}

    // Copy Constructor
    Candidate(const Candidate& other)
        : candidateId(other.candidateId), name(other.name),
          party(other.party), electionId(other.electionId), voteCount(other.voteCount) {}

    // Getters (Encapsulation)
    string getCandidateId() const { return candidateId; }
    string getName()        const { return name; }
    string getParty()       const { return party; }
    string getElectionId()  const { return electionId; }
    int    getVoteCount()   const { return voteCount; }

    // Setters
    void incrementVote() { voteCount++; }
    void setVoteCount(int v) { voteCount = v; }

    string serialize() const {
        return candidateId + "|" + name + "|" + party + "|" + electionId + "|" + to_string(voteCount);
    }

    static Candidate deserialize(const string& line) {
        stringstream ss(line);
        string id, n, p, eid, vc;
        getline(ss, id, '|'); getline(ss, n, '|');
        getline(ss, p, '|'); getline(ss, eid, '|'); getline(ss, vc, '|');
        Candidate c(id, n, p, eid);
        c.setVoteCount(stoi(vc));
        return c;
    }

    virtual void display() const {
        cout << "  [" << candidateId << "] " << name << " (" << party << ") Votes: " << voteCount << endl;
    }
};

// ============================================================
// UNIT 2 & 3 – Abstract Base Class: User
// (Abstract class with pure virtual function)
// ============================================================

class User {
protected:
    string userId;
    string username;
    string passwordHash;
    string role;

public:
    // Default Constructor
    User() : userId(""), username(""), passwordHash(""), role("user") {}

    // Parameterized Constructor
    User(const string& uid, const string& uname, const string& pwd, const string& r)
        : userId(uid), username(uname), passwordHash(pwd), role(r) {}

    // Copy Constructor
    User(const User& other)
        : userId(other.userId), username(other.username),
          passwordHash(other.passwordHash), role(other.role) {}

    // Virtual Destructor (good practice with polymorphism)
    virtual ~User() {}

    // Pure Virtual Function → makes User abstract
    virtual string getRole() const = 0;

    // Virtual function for display (overridden in derived)
    virtual void displayInfo() const {
        cout << "User [" << userId << "]: " << username << " | Role: " << role << endl;
    }

    // Getters
    string getUserId()       const { return userId; }
    string getUsername()     const { return username; }
    string getPasswordHash() const { return passwordHash; }

    // Simple hash (for demonstration; use bcrypt in production)
    static string hashPassword(const string& pwd) {
        size_t h = 0;
        for (char c : pwd) h = h * 31 + c;
        return to_string(h);
    }

    bool verifyPassword(const string& pwd) const {
        return passwordHash == hashPassword(pwd);
    }

    virtual string serialize() const {
        return userId + "|" + username + "|" + passwordHash + "|" + role;
    }
};

// ============================================================
// UNIT 3 – Derived Class: Voter (inherits User)
// ============================================================

class Voter : public User {
private:
    vector<string> votedElections;  // STL: tracks voted elections

public:
    Voter() : User() {}

    Voter(const string& uid, const string& uname, const string& pwd)
        : User(uid, uname, User::hashPassword(pwd), "voter") {}

    Voter(const Voter& other)
        : User(other), votedElections(other.votedElections) {}

    // Override pure virtual → Voter is concrete
    string getRole() const override { return "voter"; }

    // Override displayInfo
    void displayInfo() const override {
        cout << "Voter [" << userId << "]: " << username
             << " | Votes cast: " << votedElections.size() << endl;
    }

    bool hasVoted(const string& electionId) const {
        return find(votedElections.begin(), votedElections.end(), electionId)
               != votedElections.end();
    }

    void recordVote(const string& electionId) {
        votedElections.push_back(electionId);
    }

    const vector<string>& getVotedElections() const { return votedElections; }

    string serialize() const override {
        string base = User::serialize();
        for (const auto& eid : votedElections)
            base += "|VOTED:" + eid;
        return base;
    }

    static Voter deserializeVoter(const string& line) {
        stringstream ss(line);
        string uid, uname, pwd, role;
        getline(ss, uid, '|'); getline(ss, uname, '|');
        getline(ss, pwd, '|');  getline(ss, role, '|');
        Voter v;
        v.userId = uid; v.username = uname;
        v.passwordHash = pwd; v.role = role;
        string token;
        while (getline(ss, token, '|')) {
            if (token.substr(0, 6) == "VOTED:")
                v.votedElections.push_back(token.substr(6));
        }
        return v;
    }
};

// ============================================================
// UNIT 3 – Derived Class: Admin (inherits User)
// ============================================================

class Admin : public User {
private:
    vector<string> managedElections;  // STL vector

public:
    Admin() : User() {}

    Admin(const string& uid, const string& uname, const string& pwd)
        : User(uid, uname, User::hashPassword(pwd), "admin") {}

    Admin(const Admin& other)
        : User(other), managedElections(other.managedElections) {}

    string getRole() const override { return "admin"; }

    void displayInfo() const override {
        cout << "Admin [" << userId << "]: " << username
             << " | Manages " << managedElections.size() << " elections." << endl;
    }

    void addManagedElection(const string& eid) {
        managedElections.push_back(eid);
    }

    const vector<string>& getManagedElections() const { return managedElections; }

    string serialize() const override {
        string base = User::serialize();
        for (const auto& eid : managedElections)
            base += "|MANAGED:" + eid;
        return base;
    }

    static Admin deserializeAdmin(const string& line) {
        stringstream ss(line);
        string uid, uname, pwd, role;
        getline(ss, uid, '|'); getline(ss, uname, '|');
        getline(ss, pwd, '|'); getline(ss, role, '|');
        Admin a;
        a.userId = uid; a.username = uname;
        a.passwordHash = pwd; a.role = role;
        string token;
        while (getline(ss, token, '|')) {
            if (token.substr(0, 8) == "MANAGED:")
                a.managedElections.push_back(token.substr(8));
        }
        return a;
    }
};

// ============================================================
// UNIT 1 – Election Class
// ============================================================

enum class ElectionStatus { UPCOMING, ACTIVE, CLOSED };

class Election {
private:
    string electionId;
    string title;
    string description;
    ElectionStatus status;
    vector<Candidate> candidates;   // STL vector
    map<string, string> voteRecord; // STL map: voterId → candidateId

public:
    Election() : electionId(""), title(""), description(""), status(ElectionStatus::UPCOMING) {}

    Election(const string& eid, const string& t, const string& d)
        : electionId(eid), title(t), description(d), status(ElectionStatus::UPCOMING) {}

    Election(const Election& other)
        : electionId(other.electionId), title(other.title), description(other.description),
          status(other.status), candidates(other.candidates), voteRecord(other.voteRecord) {}

    // Getters
    string getElectionId()  const { return electionId; }
    string getTitle()       const { return title; }
    string getDescription() const { return description; }
    ElectionStatus getStatus() const { return status; }

    string getStatusString() const {
        switch (status) {
            case ElectionStatus::UPCOMING: return "upcoming";
            case ElectionStatus::ACTIVE:   return "active";
            case ElectionStatus::CLOSED:   return "closed";
        }
        return "unknown";
    }

    void setStatus(ElectionStatus s) { status = s; }

    void addCandidate(const Candidate& c) {
        candidates.push_back(c);
    }

    bool removeCandidate(const string& cid) {
        auto it = find_if(candidates.begin(), candidates.end(),
            [&](const Candidate& c){ return c.getCandidateId() == cid; });
        if (it != candidates.end()) { candidates.erase(it); return true; }
        return false;
    }

    const vector<Candidate>& getCandidates() const { return candidates; }
    vector<Candidate>& getCandidatesMutable() { return candidates; }

    // Cast vote — enforces one-vote-per-user
    void castVote(const string& voterId, const string& candidateId) {
        if (status != ElectionStatus::ACTIVE)
            throw VotingException("Election '" + title + "' is not currently active.");

        if (voteRecord.count(voterId))
            throw DuplicateVoteException(voterId);

        auto it = find_if(candidates.begin(), candidates.end(),
            [&](const Candidate& c){ return c.getCandidateId() == candidateId; });
        if (it == candidates.end())
            throw InvalidInputException("Candidate ID '" + candidateId + "' not found.");

        it->incrementVote();
        voteRecord[voterId] = candidateId;
    }

    bool hasVoterVoted(const string& voterId) const {
        return voteRecord.count(voterId) > 0;
    }

    // STL algorithm: sort results descending by vote count
    vector<ResultPair<string,int>> getResults() const {
        vector<ResultPair<string,int>> results;
        for (const auto& c : candidates)
            results.emplace_back(c.getName() + " (" + c.getParty() + ")", c.getVoteCount());
        sort(results.begin(), results.end(),
             [](const ResultPair<string,int>& a, const ResultPair<string,int>& b){
                 return a.value > b.value;
             });
        return results;
    }

    int getTotalVotes() const { return (int)voteRecord.size(); }

    const map<string,string>& getVoteRecord() const { return voteRecord; }

    void display() const {
        cout << "\nElection: " << title << " [" << electionId << "]" << endl;
        cout << "Status: " << getStatusString() << endl;
        cout << "Candidates:" << endl;
        for (const auto& c : candidates) c.display();
    }

    string serialize() const;
    static Election deserialize(const string& block);
};

// ============================================================
// UNIT 4 – Class Template: DataStore<T>
// Generic persistent storage for any serializable type
// ============================================================

template <typename T>
class DataStore {
private:
    string filename;
    vector<T> items;

public:
    explicit DataStore(const string& fn) : filename(fn) {}

    void add(const T& item) { items.push_back(item); }

    vector<T>& getAll() { return items; }
    const vector<T>& getAll() const { return items; }

    void clear() { items.clear(); }

    // Save all items to file
    bool save(function<string(const T&)> serializer) const {
        ofstream f(filename, ios::trunc);
        if (!f.is_open()) return false;
        for (const auto& item : items)
            f << serializer(item) << "\n---\n";
        return true;
    }

    // Load all items from file
    bool load(function<T(const string&)> deserializer) {
        ifstream f(filename);
        if (!f.is_open()) return false;
        items.clear();
        string block, line;
        while (getline(f, line)) {
            if (line == "---") {
                if (!block.empty()) {
                    try { items.push_back(deserializer(block)); }
                    catch (...) {}
                    block.clear();
                }
            } else {
                if (!block.empty()) block += "\n";
                block += line;
            }
        }
        if (!block.empty()) {
            try { items.push_back(deserializer(block)); }
            catch (...) {}
        }
        return true;
    }
};

// ============================================================
// UNIT 1/5 – VotingEngine: Central Orchestrator
// Uses STL heavily
// ============================================================

class VotingEngine {
private:
    DataStore<Voter>    voterStore;
    DataStore<Admin>    adminStore;
    DataStore<Election> electionStore;
    list<string>        auditLog;       // STL list for chronological log

    string currentTimestamp() const {
        time_t now = time(nullptr);
        char buf[20];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
        return string(buf);
    }

    void log(const string& msg) {
        auditLog.push_back("[" + currentTimestamp() + "] " + msg);
        // Persist log
        ofstream f("data/audit.log", ios::app);
        if (f.is_open()) f << auditLog.back() << "\n";
    }

public:
    VotingEngine()
        : voterStore("data/voters.dat"),
          adminStore("data/admins.dat"),
          electionStore("data/elections.dat") {
        loadAll();
    }

    void loadAll();
    void saveAll();

    // ---- AUTH ----
    string registerVoter(const string& username, const string& password);
    string loginUser(const string& username, const string& password, string& role);

    // ---- VOTER ACTIONS ----
    string castVote(const string& voterId, const string& electionId, const string& candidateId);
    string getElectionsJSON();
    string getElectionDetailJSON(const string& electionId);
    string getResultsJSON(const string& electionId);
    bool   hasVoterVoted(const string& voterId, const string& electionId);

    // ---- ADMIN ACTIONS ----
    string createElection(const string& adminId, const string& title, const string& desc);
    string addCandidate(const string& adminId, const string& electionId,
                        const string& name, const string& party);
    string removeCandidate(const string& adminId, const string& electionId, const string& cid);
    string setElectionStatus(const string& adminId, const string& electionId, const string& status);
    string getAuditLogJSON();
    string getDashboardJSON();

    const list<string>& getAuditLog() const { return auditLog; }
};

#endif // VOTING_SYSTEM_H
