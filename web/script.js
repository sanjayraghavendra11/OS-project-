// Frontend logic for Blockchain Process Auditing System
(function(){
    const API_BASE = "http://localhost:5000/api";

    const els = {
        backendStatus: document.getElementById('backend-status'),
        databaseStatus: document.getElementById('database-status'),
        auditStatus: document.getElementById('audit-status'),
        totalBlocks: document.getElementById('total-blocks'),
        latestSession: document.getElementById('latest-session'),
        verificationStatus: document.getElementById('verification-status'),
        startBtn: document.getElementById('start-audit'),
        stopBtn: document.getElementById('stop-audit'),
        verifyBtn: document.getElementById('verify-blockchain'),
        refreshBtn: document.getElementById('refresh-data'),
        captureCount: document.getElementById('capture-count'),
        interval: document.getElementById('interval'),
        tableBody: document.getElementById('blockchain-tbody'),
        sessionsBody: document.getElementById('sessions-tbody'),
        jsonDisplay: document.getElementById('json-display'),
        viewJson: document.getElementById('view-json'),
        viewTable: document.getElementById('view-table'),
        tableView: document.getElementById('table-view'),
        jsonView: document.getElementById('json-view'),
        exportBtn: document.getElementById('export-data'),
        loading: document.getElementById('loading-overlay'),
        toastContainer: document.getElementById('toast-container'),
    };

    function showLoading(show) {
        if (!els.loading) return;
        els.loading.style.display = show ? 'flex' : 'none';
    }

    function toast(message, type = 'info') {
        if (!els.toastContainer) return;
        const t = document.createElement('div');
        t.className = `toast ${type}`;
        t.innerHTML = `<span>${message}</span>`;
        els.toastContainer.appendChild(t);
        setTimeout(() => t.remove(), 4000);
    }

    async function apiGet(path) {
        const resp = await fetch(`${API_BASE}${path}`);
        return resp.json();
    }

    async function apiPost(path, body) {
        const resp = await fetch(`${API_BASE}${path}`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: body ? JSON.stringify(body) : undefined,
        });
        return resp.json();
    }

    function formatTimestamp(ts) {
        try {
            const d = new Date(ts * 1000);
            return d.toLocaleString();
        } catch { return String(ts); }
    }

    function renderBlocks(blocks) {
        els.tableBody.innerHTML = '';
        if (!blocks || !blocks.length) {
            els.tableBody.innerHTML = '<tr><td colspan="6" class="no-data">No blockchain data available</td></tr>';
            return;
        }
        for (const b of blocks) {
            const tr = document.createElement('tr');
            tr.innerHTML = `
                <td>${b.index}</td>
                <td class="timestamp-cell">${formatTimestamp(b.timestamp)}</td>
                <td class="data-preview" title="${escapeHtml(b.data)}">${escapeHtml(b.data)}</td>
                <td class="hash-cell" title="${b.prev_hash}">${b.prev_hash}</td>
                <td class="hash-cell" title="${b.hash}">${b.hash}</td>
                <td>
                    <button class="btn btn-outline" data-action="view" data-index="${b.index}"><i class="fas fa-eye"></i></button>
                    <button class="btn btn-outline" data-action="copy" data-hash="${b.hash}"><i class="fas fa-copy"></i></button>
                </td>
            `;
            els.tableBody.appendChild(tr);
        }
        els.tableBody.addEventListener('click', (e) => {
            const btn = e.target.closest('button');
            if (!btn) return;
            const action = btn.getAttribute('data-action');
            if (action === 'copy') {
                const h = btn.getAttribute('data-hash');
                navigator.clipboard.writeText(h);
                toast('Hash copied to clipboard', 'success');
            }
            if (action === 'view') {
                const idx = btn.getAttribute('data-index');
                viewJsonMode();
                apiGet('/database/blocks').then(res => {
                    if (res.blocks) {
                        const b = res.blocks.find(x => String(x.index) === String(idx));
                        els.jsonDisplay.textContent = JSON.stringify(b || {}, null, 2);
                    }
                });
            }
        }, { once: true });
    }

    function escapeHtml(str) {
        return (str || '').replace(/[&<>"]{1}/g, s => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[s]));
    }

    function viewJsonMode() {
        els.viewJson.classList.add('active');
        els.viewTable.classList.remove('active');
        els.jsonView.style.display = '';
        els.tableView.style.display = 'none';
    }

    function viewTableMode() {
        els.viewTable.classList.add('active');
        els.viewJson.classList.remove('active');
        els.tableView.style.display = '';
        els.jsonView.style.display = 'none';
    }

    async function refreshStatus() {
        try {
            const s = await apiGet('/status');
            els.backendStatus.textContent = s.backend_executable_exists ? 'OK' : 'Missing';
            els.databaseStatus.textContent = s.database_file_exists ? 'OK' : 'Missing';
            els.auditStatus.textContent = s.audit_running ? 'Running' : 'Idle';
            if (s.statistics) {
                els.totalBlocks.textContent = s.statistics.total_blocks || 0;
                if (s.statistics.latest_session && s.statistics.latest_session.session_id) {
                    els.latestSession.textContent = `${s.statistics.latest_session.session_id} (${s.statistics.latest_session.status})`;
                } else {
                    els.latestSession.textContent = '-';
                }
            }
        } catch (e) {
            els.backendStatus.textContent = 'Error';
        }
    }

    async function refreshData() {
        showLoading(true);
        try {
            const db = await apiGet('/database/blocks');
            renderBlocks(db.blocks);
            els.jsonDisplay.textContent = JSON.stringify(db, null, 2);
        } catch (e) {
            toast('Failed to fetch data', 'error');
        } finally { showLoading(false); }
    }

    async function startAudit() {
        showLoading(true);
        try {
            const res = await apiPost('/audit/run', {
                capture_count: Number(els.captureCount.value),
                interval: Number(els.interval.value)
            });
            if (res.success) {
                els.auditStatus.textContent = 'Running';
                els.startBtn.disabled = true;
                els.stopBtn.disabled = false;
                toast('Audit started', 'success');
                // Poll for data updates
                setTimeout(refreshData, 2000);
            } else {
                toast(res.error || 'Failed to start audit', 'error');
            }
        } catch (e) {
            toast('Error starting audit', 'error');
        } finally { showLoading(false); }
    }

    async function stopAudit() {
        showLoading(true);
        try {
            const res = await apiPost('/audit/stop');
            if (res.success) {
                els.auditStatus.textContent = 'Idle';
                els.startBtn.disabled = false;
                els.stopBtn.disabled = true;
                toast('Audit stopped', 'info');
            }
        } catch (e) {
            toast('Error stopping audit', 'error');
        } finally { showLoading(false); }
    }

    async function verifyChain() {
        showLoading(true);
        try {
            const res = await apiPost('/blockchain/verify');
            if (res.success && res.verified) {
                els.verificationStatus.textContent = 'Verified';
                els.verificationStatus.className = 'status-verified';
                toast('Blockchain verified', 'success');
            } else {
                els.verificationStatus.textContent = 'Failed';
                els.verificationStatus.className = 'status-failed';
                toast('Verification failed', 'error');
            }
        } catch (e) {
            toast('Verification error', 'error');
        } finally { showLoading(false); }
    }

    function exportData() {
        const data = els.jsonDisplay.textContent || '{}';
        const blob = new Blob([data], { type: 'application/json' });
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = `blockchain_export_${Date.now()}.json`;
        a.click();
        URL.revokeObjectURL(url);
    }

    // Events
    els.viewJson.addEventListener('click', () => viewJsonMode());
    els.viewTable.addEventListener('click', () => viewTableMode());
    els.refreshBtn.addEventListener('click', refreshData);
    els.startBtn.addEventListener('click', startAudit);
    els.stopBtn.addEventListener('click', stopAudit);
    els.verifyBtn.addEventListener('click', verifyChain);
    els.exportBtn.addEventListener('click', exportData);

    // Initial load
    refreshStatus();
    refreshData();
    setInterval(refreshStatus, 5000);
})();


