// Atiende a los 2 agentes locales (Claude Code + modelo Potente de Strata, puerto 8182).
// Toma encargos (.md) de cola\agente1 y cola\agente2, los ejecuta y deja el reporte en reportes\.
// Los agentes solo pueden leer y editar archivos de este proyecto: no ejecutan comandos ni usan internet.
// Se cierra solo tras 3 h sin encargos, al cerrar la ventana, o si existe el archivo ALTO en esta carpeta.
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';
import { spawn, spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const AQUI = path.dirname(fileURLToPath(import.meta.url));
const PROYECTO = path.dirname(AQUI);
const URL_MODELO = 'http://127.0.0.1:8182';
const MODELO = 'qwen3.8-flash-next-iq3_xxs';
const LIMITE_MS = 90 * 60 * 1000;
const INACTIVO_MS = 3 * 60 * 60 * 1000;

const env = {
  ...process.env,
  CLAUDE_CONFIG_DIR: path.join(os.homedir(), '.claude-local'),
  ANTHROPIC_BASE_URL: URL_MODELO, ANTHROPIC_AUTH_TOKEN: 'strata-local', ANTHROPIC_API_KEY: '',
  ANTHROPIC_MODEL: MODELO, ANTHROPIC_DEFAULT_OPUS_MODEL: MODELO, ANTHROPIC_DEFAULT_SONNET_MODEL: MODELO,
  ANTHROPIC_DEFAULT_HAIKU_MODEL: MODELO, CLAUDE_CODE_SUBAGENT_MODEL: MODELO,
  CLAUDE_CODE_MAX_CONTEXT_TOKENS: '65536', CLAUDE_CODE_MAX_OUTPUT_TOKENS: '16384',
  CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC: '1', DISABLE_AUTOUPDATER: '1', DISABLE_TELEMETRY: '1',
  API_TIMEOUT_MS: '1800000',
};
const HERRAMIENTAS = 'Read,Edit,Write,Glob,Grep';
const ARGS = ['-p', '--verbose', '--output-format', 'stream-json', '--permission-mode', 'acceptEdits',
  '--max-turns', '80', '--tools', `"${HERRAMIENTAS}"`, '--allowedTools', `"${HERRAMIENTAS}"`];

const estado = { inicio: new Date().toISOString(), latido: '', agente1: 'libre', agente2: 'libre' };
let ultimaActividad = Date.now();
const hijos = new Map();  // agente -> proceso en marcha
const matar = pid => spawnSync('taskkill', ['/pid', String(pid), '/t', '/f'], { windowsHide: true });

// Al cerrar una ventana anterior pudieron quedar agentes sueltos ocupando el modelo.
// Solo se cierran los que lanzó este programa: se reconocen por su combinación exacta de argumentos.
function cerrarSueltos() {
  const ps = "Get-CimInstance Win32_Process | Where-Object { $_.CommandLine -like '*--output-format*stream-json*--max-turns*80*--tools*Read,Edit,Write,Glob,Grep*' -and $_.Name -ne 'powershell.exe' } | ForEach-Object { $_.ProcessId }";
  const r = spawnSync('powershell', ['-NoProfile', '-Command', ps], { encoding: 'utf8', windowsHide: true });
  const pids = (r.stdout ?? '').split(/\s+/).filter(x => /^\d+$/.test(x) && Number(x) !== process.pid);
  for (const pid of pids) matar(pid);
  if (pids.length) console.log(`Se cerraron ${pids.length} procesos de una ventana anterior.`);
}
const guardarEstado = () => {
  estado.latido = new Date().toISOString();
  try { fs.writeFileSync(path.join(AQUI, 'estado.json'), JSON.stringify(estado, null, 1)); } catch {}
};
const esperar = ms => new Promise(r => setTimeout(r, ms));
const hora = () => new Date().toLocaleTimeString();
const parar = () => fs.existsSync(path.join(AQUI, 'ALTO'));

function ejecutar(agente, nombre, encargo) {
  return new Promise(resolver => {
    const registro = fs.createWriteStream(path.join(AQUI, 'reportes', `${nombre}.jsonl`));
    // Primera línea opcional del encargo: <!-- pensar: 0 --> quita el razonamiento; con otro número lo deja en esfuerzo bajo.
    // entorno.json (opcional) agrega variables y se lee en cada encargo, así que se puede ajustar sin reabrir la ventana.
    const pensar = encargo.match(/^<!-- pensar: (\d+) -->/)?.[1];
    let extra = {};
    try { extra = JSON.parse(fs.readFileSync(path.join(AQUI, 'entorno.json'), 'utf8')); } catch {}
    const entorno = { ...env, ...(extra.siempre ?? {}), ...(pensar === '0' ? extra.sinPensar : pensar ? extra.pocoPensar : {}) };
    const hijo = spawn('claude', ARGS, { cwd: PROYECTO, env: entorno, shell: true, windowsHide: true });
    hijos.set(agente, hijo);
    let resto = '', final = null, errores = '', cortado = false;
    const reloj = setTimeout(() => {
      cortado = true;
      matar(hijo.pid);
    }, LIMITE_MS);
    hijo.stdout.on('data', d => {
      registro.write(d); resto += d;
      const lineas = resto.split('\n'); resto = lineas.pop();
      for (const l of lineas) {
        try {
          const e = JSON.parse(l);
          if (e.type === 'result') final = e;
          for (const c of e.message?.content ?? [])
            if (c.type === 'tool_use') console.log(`${hora()}  ${agente}  ${c.name} ${c.input?.file_path ?? c.input?.pattern ?? ''}`);
        } catch {}
      }
    });
    hijo.stderr.on('data', d => { errores += d; });
    hijo.on('error', e => { errores += e.message; });
    hijo.on('close', codigo => {
      clearTimeout(reloj); registro.end(); hijos.delete(agente);
      const cab = `codigo=${codigo} cortado=${cortado} turnos=${final?.num_turns ?? '?'} segundos=${Math.round((final?.duration_ms ?? 0) / 1000)} error=${final?.is_error ?? '?'}`;
      fs.writeFileSync(path.join(AQUI, 'reportes', `${nombre}.md`), `${cab}\n\n${final?.result ?? '(sin resultado)'}\n${errores ? `\n## stderr\n${errores}\n` : ''}`);
      resolver(cab);
    });
    hijo.stdin.on('error', () => {});
    hijo.stdin.end(encargo);
  });
}

// Al abrir: los encargos que quedaron a medias (sin reporte) vuelven a la cola.
function retomar() {
  let previos = {};
  try { previos = JSON.parse(fs.readFileSync(path.join(AQUI, 'estado.json'), 'utf8')); } catch {}
  for (const agente of ['agente1', 'agente2']) {
    const nombre = previos[agente];
    if (!nombre || !/^[\w-]+$/.test(nombre)) continue;
    const hecho = path.join(AQUI, 'hechos', `${nombre}.md`);
    if (fs.existsSync(hecho) && !fs.existsSync(path.join(AQUI, 'reportes', `${nombre}.md`))) {
      fs.renameSync(hecho, path.join(AQUI, 'cola', agente, `${nombre}.md`));
      console.log(`Se retoma ${nombre}`);
    }
  }
}

async function atender(agente) {
  const cola = path.join(AQUI, 'cola', agente);
  while (!parar() && Date.now() - ultimaActividad < INACTIVO_MS) {
    const pendientes = fs.readdirSync(cola).filter(f => /^[\w-]+\.md$/.test(f)).sort();
    if (!pendientes.length) { await esperar(2000); continue; }
    const archivo = pendientes[0], nombre = archivo.slice(0, -3);
    const encargo = fs.readFileSync(path.join(cola, archivo), 'utf8');
    fs.renameSync(path.join(cola, archivo), path.join(AQUI, 'hechos', archivo));
    estado[agente] = nombre; guardarEstado();
    console.log(`\n${hora()}  ${agente} EMPIEZA ${nombre}`);
    const fin = await ejecutar(agente, nombre, encargo);
    console.log(`${hora()}  ${agente} TERMINA ${nombre}: ${fin}\n`);
    estado[agente] = 'libre'; ultimaActividad = Date.now(); guardarEstado();
  }
}

cerrarSueltos();
retomar();
for (const senal of ['SIGHUP', 'SIGINT', 'SIGTERM', 'SIGBREAK'])
  process.on(senal, () => { for (const h of hijos.values()) matar(h.pid); process.exit(0); });
// El coordinador puede cancelar un encargo dejando un archivo cancelar-agente1 o cancelar-agente2.
setInterval(() => {
  for (const [agente, h] of hijos) {
    const aviso = path.join(AQUI, `cancelar-${agente}`);
    if (fs.existsSync(aviso)) { try { fs.unlinkSync(aviso); } catch {} matar(h.pid); console.log(`${hora()}  ${agente} cancelado`); }
  }
}, 2000);
setInterval(() => { if (estado.agente1 !== 'libre' || estado.agente2 !== 'libre') ultimaActividad = Date.now(); guardarEstado(); }, 5000);
guardarEstado();
console.log('Dos agentes locales listos (modelo Potente). Deja esta ventana abierta; ciérrala para detenerlos.\n');
await Promise.all([atender('agente1'), atender('agente2')]);
estado.agente1 = estado.agente2 = 'detenido'; guardarEstado();
process.exit(0);
