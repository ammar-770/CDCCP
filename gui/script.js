// Configure Monaco Editor
require.config({ paths: { 'vs': 'https://cdnjs.cloudflare.com/ajax/libs/monaco-editor/0.44.0/min/vs' }});

require(['vs/editor/editor.main'], function() {
    monaco.languages.register({ id: 'luau' });
    monaco.languages.setMonarchTokensProvider('luau', {
        tokenizer: {
            root: [
                [/\b(?:local|if|then|elseif|else|end|while|do|print|and|or|not)\b/, "keyword"],
                [/\b(?:true|false)\b/, "keyword"],
                [/\b(?:int|bool)\b/, "type.identifier"],
                [/\d+/, "number"],
                [/[a-zA-Z_]\w*/, "identifier"],
                [/[=+\-*/<>\\:~]+/, "operator"],
            ]
        }
    });
    try {
        window.editor = monaco.editor.create(document.getElementById('editor-container'), {
            value: "local x : int = 10\nlocal y : bool = true\n\nif x > 5 then\n   print(x)\nend",
            language: 'luau',
            theme: 'vs-dark',
            minimap: { enabled: false },
            automaticLayout: true,
            fontSize: 14,
            fontFamily: "'Fira Code', monospace",
            padding: { top: 16 }
        });
    } catch (e) {
        showFallback();
    }
});

setTimeout(() => { if (!window.editor) showFallback(); }, 5000);

function showFallback() {
    document.getElementById('editor-container').style.display = 'none';
    document.getElementById('fallback-editor').style.display = 'block';
}

// ─── Output Renderer ─────────────────────────────────────────────────────────
function escapeHtml(t) {
    return t.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
}

function renderOutput(rawText) {
    const out = document.getElementById('outputConsole');

    // Clean raw text: strip box-drawing characters (╔╗╚╝║ etc.)
    const lines = rawText.split('\n').map(l =>
        l.replace(/[^\x20-\x7E\t]/g, ch => {
            // Keep printable ASCII, strip everything else (box chars, garbled bytes)
            return '';
        }).trimEnd()
    ).filter((l, i, arr) => {
        // Remove lines that are now empty or only dashes/equals after stripping
        return !/^[\s\-=]+$/.test(l) || l.trim().length === 0 && arr[i-1] !== '';
    });

    const phases = [
        { marker: 'Phase 1: Lexical Analysis',      icon: '🔍', label: 'Phase 1 — Lexical Analysis' },
        { marker: 'Phase 2: Parsing',               icon: '🌲', label: 'Phase 2 — Parsing (AST)' },
        { marker: 'Phase 3: Semantic',              icon: '✅', label: 'Phase 3 — Semantic + Type Checking' },
        { marker: 'Phase 4: IR Code Generation',    icon: '⚙️', label: 'Phase 4 — IR Code Generation' },
    ];

    let html = '';
    let titleLines = [];
    let currentPhase = null;
    let phaseLines = [];
    let inPhase = false;

    function flushPhase() {
        if (!currentPhase) return;
        html += `<div class="phase-block">`;
        html += `<div class="phase-header">${currentPhase.icon} ${currentPhase.label}</div>`;
        html += `<div class="phase-content">`;
        for (const line of phaseLines) renderLine(line);
        html += `</div></div>`;
        phaseLines = [];
        currentPhase = null;
    }

    function renderLine(line) {
        const trimmed = line.trim();
        if (!trimmed) return;

        // Token row: [TOKEN_TYPE    ]  'lexeme'  (line N)
        const tokenMatch = trimmed.match(/^\[(\w+)\s*\]\s+'(.+?)'\s+\(line (\d+)\)/);
        if (tokenMatch) {
            html += `<div class="token-row">
                <span class="token-type">${tokenMatch[1]}</span>
                <span class="token-lexeme">'${escapeHtml(tokenMatch[2])}'</span>
                <span class="token-line">line ${tokenMatch[3]}</span>
            </div>`;
            return;
        }

        // AST separator lines
        if (trimmed.startsWith('--- Abstract Syntax Tree') || trimmed.startsWith('--')) {
            html += `<div class="ast-separator">${escapeHtml(trimmed)}</div>`;
            return;
        }

        // AST Stmt nodes: [Stmt: ...] or [Expr: ...]
        const astMatch = trimmed.match(/^(\[(?:Stmt|Expr): ([^\]]+)\])(.*)/);
        if (astMatch) {
            const indent = (line.length - line.trimStart().length) / 2;
            const kind = astMatch[2];
            const rest = astMatch[3].trim();
            const isStmt = astMatch[1].startsWith('[Stmt');
            html += `<div class="ast-node" style="padding-left:${Math.max(0,indent*12)}px">
                <span class="ast-badge ${isStmt ? 'ast-stmt' : 'ast-expr'}">${isStmt ? 'STMT' : 'EXPR'}</span>
                <span class="ast-kind">${escapeHtml(kind)}</span>
                ${rest ? `<span class="ast-value">${escapeHtml(rest)}</span>` : ''}
            </div>`;
            return;
        }

        // Phase 3 step labels
        if (trimmed.startsWith('[TypeCheck]')) {
            const msg = trimmed.replace('[TypeCheck]', '').trim();
            html += `<div class="step-row step-typecheck">
                <span class="step-badge typecheck-badge">TypeCheck</span>
                <span>${escapeHtml(msg)}</span>
            </div>`;
            return;
        }
        if (trimmed.startsWith('[SymbolTable]')) {
            const msg = trimmed.replace('[SymbolTable]', '').trim();
            html += `<div class="step-row step-symboltable">
                <span class="step-badge symboltable-badge">SymbolTable</span>
                <span>${escapeHtml(msg)}</span>
            </div>`;
            return;
        }

        // IR instructions: "N   OP  arg"
        const irMatch = trimmed.match(/^(\d+)\s+([A-Z_]+)(?:\s+(.+))?$/);
        if (irMatch) {
            html += `<div class="ir-row">
                <span class="ir-num">${irMatch[1]}</span>
                <span class="ir-op">${irMatch[2]}</span>
                ${irMatch[3] ? `<span class="ir-arg">${escapeHtml(irMatch[3])}</span>` : ''}
            </div>`;
            return;
        }

        // IR labels: "label_name:"
        if (/^\w+:$/.test(trimmed)) {
            html += `<div class="ir-label">${escapeHtml(trimmed)}</div>`;
            return;
        }

        // Info / general lines
        html += `<div class="info-line">${escapeHtml(trimmed)}</div>`;
    }

    for (const line of lines) {
        const matched = phases.find(p => line.includes(p.marker));
        if (matched) {
            flushPhase();
            currentPhase = matched;
            inPhase = true;
            continue;
        }
        if (inPhase) {
            phaseLines.push(line);
        } else {
            if (line.trim()) titleLines.push(line.trim());
        }
    }
    flushPhase();

    let final = '';
    if (titleLines.length)
        final += `<div class="compiler-title">${titleLines.join('<br>')}</div>`;
    final += html;

    if (rawText.includes('Compilation successful')) {
        final += `<div class="compilation-success">✔ Compilation Successful — all 4 phases passed</div>`;
    } else {
        const errLines = rawText.split('\n').filter(l => /ERROR|error/.test(l) && l.trim());
        if (errLines.length)
            final += `<div class="compilation-error">✘ Compilation Failed<br>${errLines.map(escapeHtml).join('<br>')}</div>`;
    }

    out.innerHTML = final;
}

// ─── Compile Button ───────────────────────────────────────────────────────────
const compileBtn = document.getElementById('compileBtn');
const outputConsole = document.getElementById('outputConsole');
const compileStatus = document.getElementById('compileStatus');

compileBtn.addEventListener('click', async () => {
    let code = window.editor ? window.editor.getValue()
                             : document.getElementById('fallback-editor').value;

    compileBtn.style.transform = 'scale(0.95)';
    setTimeout(() => compileBtn.style.transform = '', 120);

    compileStatus.textContent = 'Compiling...';
    compileStatus.className = 'status-indicator compiling';
    outputConsole.innerHTML = '<div class="info-line" style="color:#94a3b8;animation:pulse 1s infinite alternate">Running compiler...</div>';

    try {
        const response = await fetch('/compile', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ code })
        });
        const data = await response.json();
        renderOutput(data.output || 'No output returned.');
        if (data.output.includes('Compilation successful')) {
            compileStatus.textContent = 'Success';
            compileStatus.className = 'status-indicator';
        } else {
            compileStatus.textContent = 'Failed';
            compileStatus.className = 'status-indicator error';
        }
    } catch (err) {
        outputConsole.innerHTML = `<div class="compilation-error">Network error: ${escapeHtml(err.message)}</div>`;
        compileStatus.textContent = 'Error';
        compileStatus.className = 'status-indicator error';
    }
});
