// ============================================================
//  Online Voting System - Node.js Bridge Server
//  Connects Web Frontend ↔ C++ Core Engine
// ============================================================

const express  = require('express');
const { exec } = require('child_process');
const path     = require('path');
const cors     = require('cors');

const app    = express();
const PORT   = 3000;
const CPP_EXE = path.join(__dirname, 'voting_system');

app.use(cors());
app.use(express.json());
app.use(express.static(path.join(__dirname, 'public')));

// ── Helper: run C++ executable ──────────────────────────────
function runCpp(args) {
    return new Promise((resolve, reject) => {
        // Sanitize each arg: strip shell-special characters
        const safeArgs = args.map(a =>
            '"' + String(a).replace(/["`$\\!|;&<>(){}*?[\]~]/g, '') + '"'
        ).join(' ');
        const cmd = `${CPP_EXE} ${safeArgs}`;
        exec(cmd, { cwd: __dirname, timeout: 5000 }, (err, stdout, stderr) => {
            if (err && !stdout) return reject(new Error(stderr || err.message));
            resolve(stdout.trim());
        });
    });
}

function parseJSON(raw) {
    try { return JSON.parse(raw); }
    catch { return { success: false, error: 'C++ engine parse error: ' + raw }; }
}

// ── AUTH ROUTES ─────────────────────────────────────────────

app.post('/api/register', async (req, res) => {
    const { username, password } = req.body;
    if (!username || !password)
        return res.json({ success: false, error: 'Username and password required.' });
    try {
        const out = await runCpp(['register', username, password]);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

app.post('/api/login', async (req, res) => {
    const { username, password } = req.body;
    if (!username || !password)
        return res.json({ success: false, error: 'Credentials required.' });
    try {
        const out = await runCpp(['login', username, password]);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

// ── ELECTION ROUTES ─────────────────────────────────────────

app.get('/api/elections', async (req, res) => {
    try {
        const out = await runCpp(['get_elections']);
        res.json({ success: true, elections: JSON.parse(out) });
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

app.get('/api/elections/:id', async (req, res) => {
    try {
        const out = await runCpp(['get_election', req.params.id]);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

app.get('/api/elections/:id/results', async (req, res) => {
    try {
        const out = await runCpp(['get_results', req.params.id]);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

app.get('/api/elections/:id/voted/:voterId', async (req, res) => {
    try {
        const out = await runCpp(['has_voted', req.params.voterId, req.params.id]);
        res.json({ success: true, voted: out === 'true' });
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

// ── VOTING ROUTE ────────────────────────────────────────────

app.post('/api/vote', async (req, res) => {
    const { voterId, electionId, candidateId } = req.body;
    if (!voterId || !electionId || !candidateId)
        return res.json({ success: false, error: 'Missing vote parameters.' });
    try {
        const out = await runCpp(['cast_vote', voterId, electionId, candidateId]);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

// ── ADMIN ROUTES ─────────────────────────────────────────────

app.post('/api/admin/elections', async (req, res) => {
    const { adminId, title, description } = req.body;
    if (!adminId || !title)
        return res.json({ success: false, error: 'adminId and title required.' });
    try {
        const out = await runCpp(['create_election', adminId, title, description || '']);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

app.post('/api/admin/elections/:id/candidates', async (req, res) => {
    const { adminId, name, party } = req.body;
    try {
        const out = await runCpp(['add_candidate', adminId, req.params.id, name, party || 'Independent']);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

app.delete('/api/admin/elections/:id/candidates/:cid', async (req, res) => {
    const { adminId } = req.body;
    try {
        const out = await runCpp(['remove_candidate', adminId, req.params.id, req.params.cid]);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

app.patch('/api/admin/elections/:id/status', async (req, res) => {
    const { adminId, status } = req.body;
    try {
        const out = await runCpp(['set_status', adminId, req.params.id, status]);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

app.get('/api/admin/dashboard', async (req, res) => {
    try {
        const out = await runCpp(['dashboard']);
        res.json(parseJSON(out));
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

app.get('/api/admin/audit', async (req, res) => {
    try {
        const out = await runCpp(['audit_log']);
        res.json({ success: true, log: JSON.parse(out) });
    } catch (e) {
        res.json({ success: false, error: e.message });
    }
});

// ── START ────────────────────────────────────────────────────

app.listen(PORT, () => {
    console.log(`✅ Voting System Server running at http://localhost:${PORT}`);
    console.log(`   C++ engine: ${CPP_EXE}`);
});
