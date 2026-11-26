#pragma once
#include <pgmspace.h>

const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>SafeStep — Monitor de Quedas</title>
  <style>
    :root {
      --bg: #0b101b;
      --surface: #131b2e;
      --surface-2: #1b2640;
      --border: rgba(255, 255, 255, 0.08);
      --text: #f1f5f9;
      --muted: #94a3b8;
      --ok: #10b981;
      --ok-bg: rgba(16, 185, 129, 0.14);
      --warn: #f59e0b;
      --warn-bg: rgba(245, 158, 11, 0.16);
      --danger: #ef4444;
      --danger-bg: rgba(239, 68, 68, 0.18);
      --accent: #38bdf8;
      --radius: 16px;
    }

    * { box-sizing: border-box; margin: 0; padding: 0; }

    body {
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      background: var(--bg);
      color: var(--text);
      min-height: 100vh;
      padding: 16px;
      padding-bottom: 40px;
      -webkit-font-smoothing: antialiased;
    }

    .app {
      max-width: 520px;
      margin: 0 auto;
      display: flex;
      flex-direction: column;
      gap: 14px;
    }

    header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 4px 2px;
    }

    .brand {
      display: flex;
      align-items: center;
      gap: 10px;
    }

    .brand-dot {
      width: 12px;
      height: 12px;
      border-radius: 50%;
      background: var(--ok);
      box-shadow: 0 0 12px var(--ok);
    }

    .brand h1 {
      font-size: 1.15rem;
      font-weight: 700;
      letter-spacing: -0.02em;
    }

    .brand small {
      display: block;
      font-size: 0.75rem;
      color: var(--muted);
    }

    .conn-pill {
      font-size: 0.75rem;
      font-weight: 600;
      padding: 6px 10px;
      border-radius: 999px;
      background: var(--surface);
      border: 1px solid var(--border);
      color: var(--muted);
    }

    .conn-pill.online { color: var(--ok); border-color: rgba(16, 185, 129, 0.35); }
    .conn-pill.offline { color: var(--danger); border-color: rgba(239, 68, 68, 0.35); }

    .status-card {
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: var(--radius);
      padding: 20px;
      transition: border-color 0.25s, background 0.25s;
    }

    .status-card.MONITORANDO {
      border-color: rgba(16, 185, 129, 0.35);
      background: linear-gradient(180deg, var(--ok-bg), var(--surface) 75%);
    }

    .status-card.PRE_ALARME {
      border-color: rgba(245, 158, 11, 0.6);
      background: linear-gradient(180deg, var(--warn-bg), var(--surface) 75%);
      animation: pulseWarn 1.1s infinite;
    }

    .status-card.EMERGENCIA {
      border-color: rgba(239, 68, 68, 0.8);
      background: linear-gradient(180deg, var(--danger-bg), var(--surface) 75%);
      animation: pulseDanger 0.75s infinite;
    }

    @keyframes pulseWarn {
      0%, 100% { box-shadow: 0 0 0 0 rgba(245, 158, 11, 0.35); }
      50% { box-shadow: 0 0 0 10px rgba(245, 158, 11, 0); }
    }

    @keyframes pulseDanger {
      0%, 100% { box-shadow: 0 0 0 0 rgba(239, 68, 68, 0.45); }
      50% { box-shadow: 0 0 0 14px rgba(239, 68, 68, 0); }
    }

    .status-label {
      font-size: 0.75rem;
      text-transform: uppercase;
      letter-spacing: 0.08em;
      color: var(--muted);
      font-weight: 600;
    }

    .status-title {
      font-size: 1.65rem;
      font-weight: 800;
      margin-top: 4px;
      letter-spacing: -0.02em;
    }

    .status-card.MONITORANDO .status-title { color: var(--ok); }
    .status-card.PRE_ALARME .status-title { color: var(--warn); }
    .status-card.EMERGENCIA .status-title { color: var(--danger); }

    .status-sub {
      margin-top: 6px;
      font-size: 0.9rem;
      color: var(--muted);
    }

    .countdown {
      display: none;
      margin-top: 14px;
      font-size: 2.4rem;
      font-weight: 800;
      color: var(--warn);
      font-variant-numeric: tabular-nums;
    }

    .status-card.PRE_ALARME .countdown { display: block; }

    .metrics {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 10px;
    }

    .metric {
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: 14px;
      padding: 14px 12px;
    }

    .metric span {
      display: block;
      font-size: 0.72rem;
      color: var(--muted);
      margin-bottom: 6px;
    }

    .metric strong {
      font-size: 1.25rem;
      font-weight: 700;
      font-variant-numeric: tabular-nums;
    }

    .card {
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: var(--radius);
      padding: 16px;
    }

    .card-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      margin-bottom: 12px;
    }

    .card-header h2 {
      font-size: 0.92rem;
      font-weight: 600;
    }

    .legend {
      display: flex;
      gap: 10px;
      font-size: 0.72rem;
      color: var(--muted);
    }

    canvas {
      width: 100%;
      height: 150px;
      display: block;
      border-radius: 10px;
      background: #0d1424;
    }

    .actions {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
    }

    button {
      font-family: inherit;
      font-size: 0.9rem;
      font-weight: 600;
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 14px 12px;
      cursor: pointer;
      color: var(--text);
      background: var(--surface-2);
      transition: transform 0.08s, opacity 0.15s;
      min-height: 48px;
    }

    button:active { transform: scale(0.98); }
    button:disabled { opacity: 0.5; cursor: not-allowed; }

    .btn-full { grid-column: 1 / -1; }
    .btn-ok { background: var(--ok); color: #052e16; border: none; }
    .btn-warn { background: var(--warn); color: #271500; border: none; }
    .btn-danger { background: var(--danger); color: #fff; border: none; }
    .btn-ghost { background: var(--surface); }

    .events {
      list-style: none;
      display: flex;
      flex-direction: column;
      gap: 8px;
      max-height: 160px;
      overflow-y: auto;
    }

    .events li {
      font-size: 0.82rem;
      padding: 8px 10px;
      border-radius: 10px;
      background: var(--surface-2);
      display: flex;
      justify-content: space-between;
      gap: 8px;
    }

    .events time { color: var(--muted); font-variant-numeric: tabular-nums; }

    dialog {
      margin: auto;
      width: min(92vw, 420px);
      background: var(--surface);
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: var(--radius);
      padding: 20px;
    }

    dialog::backdrop {
      background: rgba(2, 6, 23, 0.72);
      backdrop-filter: blur(4px);
    }

    .field {
      display: flex;
      flex-direction: column;
      gap: 6px;
      margin-bottom: 12px;
    }

    .field label {
      font-size: 0.82rem;
      color: var(--muted);
    }

    .field input {
      background: var(--bg);
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 12px;
      font-size: 1rem;
    }

    .dialog-actions {
      display: flex;
      gap: 10px;
      margin-top: 16px;
    }

    .dialog-actions button { flex: 1; }

    .toast {
      position: fixed;
      bottom: 18px;
      left: 50%;
      transform: translateX(-50%) translateY(20px);
      background: #1e293b;
      color: var(--text);
      border: 1px solid var(--border);
      padding: 10px 16px;
      border-radius: 999px;
      font-size: 0.85rem;
      font-weight: 600;
      opacity: 0;
      pointer-events: none;
      transition: opacity 0.2s, transform 0.2s;
      z-index: 99;
    }

    .toast.show { opacity: 1; transform: translateX(-50%) translateY(0); }
  </style>
</head>
<body>
  <main class="app">
    <header>
      <div class="brand">
        <div class="brand-dot" id="brandDot"></div>
        <div>
          <h1>SafeStep</h1>
          <small>Detector de Queda Vestível</small>
        </div>
      </div>
      <div class="conn-pill" id="connPill">Conectando...</div>
    </header>

    <section class="status-card MONITORANDO" id="statusCard" aria-live="polite">
      <div class="status-label">Estado Atual</div>
      <div class="status-title" id="statusTitle">MONITORANDO</div>
      <div class="status-sub" id="statusSub">Movimento normal. Sistema ativo e operando.</div>
      <div class="countdown" id="countdown">10.0 s</div>
    </section>

    <section class="metrics">
      <div class="metric">
        <span>Aceleração (A)</span>
        <strong id="valAccel">1.00 g</strong>
      </div>
      <div class="metric">
        <span>Inclinação</span>
        <strong id="valAngle">0°</strong>
      </div>
      <div class="metric">
        <span>Estágio IMU</span>
        <strong id="valStage">Normal</strong>
      </div>
    </section>

    <section class="card">
      <div class="card-header">
        <h2>Aceleração em Tempo Real (g)</h2>
        <div class="legend">
          <span style="color:#38bdf8">— A(g)</span>
          <span style="color:#ef4444">-- Impacto</span>
        </div>
      </div>
      <canvas id="chart" width="460" height="150"></canvas>
    </section>

    <section class="actions">
      <button class="btn-ok btn-full" id="btnCancelar" style="display:none" onclick="enviarAcao('/api/cancelar', this)">
        Estou bem — Cancelar Pré-Alarme
      </button>
      <button class="btn-warn btn-full" id="btnReset" style="display:none" onclick="enviarAcao('/api/reset', this)">
        Resetar Emergência
      </button>
      <button class="btn-ghost" onclick="enviarAcao('/api/calibrar', this)">Calibrar Vertical</button>
      <button class="btn-ghost" onclick="abrirConfig()">Ajustar Limiares</button>
      <button class="btn-ghost" id="btnSom" onclick="alternarSom()">Som no Celular: OFF</button>
      <button class="btn-danger" onclick="enviarAcao('/api/panico', this)">Botão de Pânico</button>
    </section>

    <section class="card">
      <div class="card-header">
        <h2>Registro de Eventos</h2>
      </div>
      <ul class="events" id="eventList">
        <li><span>Sistema iniciado</span><time>--:--</time></li>
      </ul>
    </section>
  </main>

  <dialog id="dlgConfig">
    <h2 style="margin-bottom:14px;font-size:1.05rem;">Calibração de Limiares</h2>
    <form id="formConfig" onsubmit="salvarConfig(event)">
      <div class="field">
        <label for="inQueda">Queda Livre (g) — padrão 0.45</label>
        <input id="inQueda" type="number" step="0.05" min="0.1" max="0.9" inputmode="decimal" required>
      </div>
      <div class="field">
        <label for="inImpacto">Impacto (g) — padrão 2.60</label>
        <input id="inImpacto" type="number" step="0.1" min="1.5" max="6.0" inputmode="decimal" required>
      </div>
      <div class="field">
        <label for="inAngulo">Ângulo Deitado (°) — padrão 60</label>
        <input id="inAngulo" type="number" step="1" min="25" max="85" inputmode="numeric" required>
      </div>
      <div class="field">
        <label for="inTempo">Pré-Alarme (segundos) — padrão 10</label>
        <input id="inTempo" type="number" step="1" min="3" max="30" inputmode="numeric" required>
      </div>
      <div class="dialog-actions">
        <button type="button" class="btn-ghost" onclick="dlgConfig.close()">Cancelar</button>
        <button type="submit" class="btn-ok" id="btnSalvarCfg">Salvar</button>
      </div>
    </form>
  </dialog>

  <div class="toast" id="toast"></div>

  <script>
    const estadoUI = {
      status: 'MONITORANDO',
      accelG: 1.0,
      angulo: 0,
      estagio: 'Normal',
      restanteMs: 0,
      limiarQueda: 0.45,
      limiarImpacto: 2.6,
      anguloMin: 60,
      tempoPreMs: 10000,
      somAtivo: false,
      historicoG: Array(80).fill(1.0),
      eventos: []
    };

    let ultimoEstado = 'MONITORANDO';
    let audioCtx = null;
    const dlgConfig = document.getElementById('dlgConfig');

    dlgConfig.addEventListener('click', (e) => {
      if (e.target === dlgConfig) dlgConfig.close();
    });

    function escaparHtml(str) {
      return String(str).replace(/[&<>"']/g, m => ({
        '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
      }[m]));
    }

    function toast(msg) {
      const el = document.getElementById('toast');
      el.textContent = msg;
      el.classList.add('show');
      clearTimeout(toast._t);
      toast._t = setTimeout(() => el.classList.remove('show'), 2600);
    }

    function alternarSom() {
      estadoUI.somAtivo = !estadoUI.somAtivo;
      if (estadoUI.somAtivo && !audioCtx) {
        audioCtx = new (window.AudioContext || window.webkitAudioContext)();
      }
      document.getElementById('btnSom').textContent = 'Som no Celular: ' + (estadoUI.somAtivo ? 'ON' : 'OFF');
      toast(estadoUI.somAtivo ? 'Alerta sonoro ativado no celular' : 'Alerta sonoro desativado');
    }

    function tocarBipe(freq, duracao) {
      if (!estadoUI.somAtivo || !audioCtx) return;
      try {
        const osc = audioCtx.createOscillator();
        const gain = audioCtx.createGain();
        osc.type = 'sine';
        osc.frequency.value = freq;
        gain.gain.value = 0.12;
        osc.connect(gain);
        gain.connect(audioCtx.destination);
        osc.start();
        osc.stop(audioCtx.currentTime + duracao);
      } catch (_) {}
    }

    function registrarEventoLocal(texto) {
      const agora = new Date();
      const hora = agora.toTimeString().slice(0, 8);
      estadoUI.eventos.unshift({ texto, hora });
      if (estadoUI.eventos.length > 12) estadoUI.eventos.pop();
      const lista = document.getElementById('eventList');
      lista.innerHTML = estadoUI.eventos.map(ev =>
        `<li><span>${escaparHtml(ev.texto)}</span><time>${escaparHtml(ev.hora)}</time></li>`
      ).join('');
    }

    function desenharGrafico() {
      const canvas = document.getElementById('chart');
      const ctx = canvas.getContext('2d');
      const w = canvas.width, h = canvas.height;
      const maxG = 4.0;

      ctx.clearRect(0, 0, w, h);

      // Linhas de referencia (1g e limiar impacto)
      const y1g = h - (1.0 / maxG) * h;
      const yImp = h - (Math.min(estadoUI.limiarImpacto, maxG) / maxG) * h;
      const yQueda = h - (estadoUI.limiarQueda / maxG) * h;

      ctx.setLineDash([4, 4]);
      ctx.strokeStyle = 'rgba(148,163,184,0.25)';
      ctx.beginPath(); ctx.moveTo(0, y1g); ctx.lineTo(w, y1g); ctx.stroke();

      ctx.strokeStyle = 'rgba(239,68,68,0.65)';
      ctx.beginPath(); ctx.moveTo(0, yImp); ctx.lineTo(w, yImp); ctx.stroke();

      ctx.strokeStyle = 'rgba(245,158,11,0.55)';
      ctx.beginPath(); ctx.moveTo(0, yQueda); ctx.lineTo(w, yQueda); ctx.stroke();
      ctx.setLineDash([]);

      // Curva de aceleracao
      ctx.strokeStyle = '#38bdf8';
      ctx.lineWidth = 2.2;
      ctx.beginPath();
      const dados = estadoUI.historicoG;
      dados.forEach((v, i) => {
        const x = (i / (dados.length - 1)) * w;
        const y = h - (Math.min(v, maxG) / maxG) * h;
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      });
      ctx.stroke();
    }

    function render() {
      const card = document.getElementById('statusCard');
      card.className = 'status-card ' + estadoUI.status;

      const title = document.getElementById('statusTitle');
      const sub = document.getElementById('statusSub');
      const dot = document.getElementById('brandDot');

      if (estadoUI.status === 'MONITORANDO') {
        title.textContent = 'MONITORANDO';
        sub.textContent = 'Movimento normal. Sistema ativo e operando.';
        dot.style.background = 'var(--ok)';
        dot.style.boxShadow = '0 0 12px var(--ok)';
      } else if (estadoUI.status === 'PRE_ALARME') {
        title.textContent = 'PRÉ-ALARME';
        sub.textContent = 'Possível queda detectada! Cancele se estiver bem.';
        dot.style.background = 'var(--warn)';
        dot.style.boxShadow = '0 0 12px var(--warn)';
      } else {
        title.textContent = 'EMERGÊNCIA';
        sub.textContent = 'Queda confirmada! Aviso de socorro disparado.';
        dot.style.background = 'var(--danger)';
        dot.style.boxShadow = '0 0 14px var(--danger)';
      }

      document.getElementById('countdown').textContent = (estadoUI.restanteMs / 1000).toFixed(1) + ' s';
      document.getElementById('valAccel').textContent = estadoUI.accelG.toFixed(2) + ' g';
      document.getElementById('valAngle').textContent = Math.round(estadoUI.angulo) + '°';
      document.getElementById('valStage').textContent = estadoUI.estagio;

      document.getElementById('btnCancelar').style.display = estadoUI.status === 'PRE_ALARME' ? 'block' : 'none';
      document.getElementById('btnReset').style.display = estadoUI.status === 'EMERGENCIA' ? 'block' : 'none';

      desenharGrafico();
    }

    async function atualizarDados() {
      const pill = document.getElementById('connPill');
      try {
        const res = await fetch('/api/status', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const d = await res.json();

        estadoUI.status = d.estado;
        estadoUI.accelG = d.accelG;
        estadoUI.angulo = d.angulo;
        estadoUI.estagio = d.estagio;
        estadoUI.restanteMs = d.restanteMs;
        estadoUI.limiarQueda = d.limiarQueda;
        estadoUI.limiarImpacto = d.limiarImpacto;
        estadoUI.anguloMin = d.anguloMin;
        estadoUI.tempoPreMs = d.tempoPreMs;

        estadoUI.historicoG.push(d.accelG);
        if (estadoUI.historicoG.length > 80) estadoUI.historicoG.shift();

        if (d.estado !== ultimoEstado) {
          if (d.estado === 'PRE_ALARME') {
            registrarEventoLocal('Pré-alarme disparado (A=' + d.accelG.toFixed(2) + 'g)');
            tocarBipe(720, 0.25);
          } else if (d.estado === 'EMERGENCIA') {
            registrarEventoLocal('EMERGÊNCIA confirmada!');
            tocarBipe(980, 0.6);
          } else {
            registrarEventoLocal('Retornou ao modo Monitorando');
          }
          ultimoEstado = d.estado;
        } else if (d.estado === 'EMERGENCIA') {
          tocarBipe(920, 0.15);
        }

        pill.textContent = 'ESP32 Online';
        pill.className = 'conn-pill online';
        render();
      } catch (e) {
        pill.textContent = 'Sem conexão';
        pill.className = 'conn-pill offline';
      }
    }

    async function enviarAcao(url, btn) {
      if (btn) btn.disabled = true;
      try {
        const res = await fetch(url, { method: 'POST' });
        const txt = await res.text();
        toast(txt || 'Comando enviado');
        await atualizarDados();
      } catch (e) {
        toast('Erro ao comunicar com ESP32');
      } finally {
        if (btn) btn.disabled = false;
      }
    }

    function abrirConfig() {
      document.getElementById('inQueda').value = estadoUI.limiarQueda;
      document.getElementById('inImpacto').value = estadoUI.limiarImpacto;
      document.getElementById('inAngulo').value = estadoUI.anguloMin;
      document.getElementById('inTempo').value = Math.round(estadoUI.tempoPreMs / 1000);
      dlgConfig.showModal();
    }

    async function salvarConfig(e) {
      e.preventDefault();
      const btn = document.getElementById('btnSalvarCfg');
      btn.disabled = true;
      const body = new URLSearchParams({
        queda: document.getElementById('inQueda').value,
        impacto: document.getElementById('inImpacto').value,
        angulo: document.getElementById('inAngulo').value,
        tempo: document.getElementById('inTempo').value
      });
      try {
        const res = await fetch('/api/config', { method: 'POST', body });
        if (!res.ok) throw new Error();
        toast('Limiares atualizados!');
        dlgConfig.close();
        await atualizarDados();
      } catch (_) {
        toast('Falha ao salvar limiares');
      } finally {
        btn.disabled = false;
      }
    }

    registrarEventoLocal('Dashboard carregado');
    setInterval(atualizarDados, 250);
    atualizarDados();
  </script>
</body>
</html>
)rawliteral";
