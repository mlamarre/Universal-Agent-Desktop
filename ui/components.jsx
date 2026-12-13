import { useRef, useEffect, useState, memo, isValidElement, Fragment } from "react";
import { turns, elapsed } from './session-view.mjs';
import Markdown from "react-markdown";
import gfm from "remark-gfm";
import {
  X,
  Check,
  Copy,
  GitFork,
  Terminal,
  ChevronDown,
  ChevronLeft,
  ChevronRight,
  ZoomIn,
  ZoomOut,
  BookOpen,
  ArrowUpRight,
  FilePenLine,
  FileSearch,
  Users,
  LoaderCircle,
  Clock,
  CornerDownLeft,
  NotebookPen,
  FolderOpen,
  Globe,
} from "lucide-react";
export const api = window.desktop.call;
export const baseName = (p) => p?.split(/[\\/]/).filter(Boolean).at(-1) || p;
export const pretty = (m) =>
  m?.id === "gpt-6.3-astra" ? "GPT-6.3 Astra" : m?.name || m?.id || "Connect model";
export const agentNames = { claude: "Claude Code", agy: "Antigravity", gemini: "Gemini CLI", local: "Local parallel team" };
const vendorLabel = { "claude-code": "Claude", antigravity: "Antigravity", anthropic: "Claude", google: "Gemini", openai: "GPT" };
export const speaker = (provider) => vendorLabel[provider] || (String(provider || "").startsWith("desktop-") ? "Local" : "Agent");
export const vendor = (provider = "") =>
  /^(claude-code|anthropic)$/.test(provider)
    ? "claude"
    : /^(antigravity|google)/.test(provider)
      ? "gemini"
      : /^openai/.test(provider)
        ? "gpt"
        : /^(desktop-|lmstudio|ollama|llama|local)/.test(provider)
          ? "local"
          : "";
const toolKind = (name = "", failed) =>
  failed
    ? "error"
    : /consult|implement|agent|task/i.test(name)
      ? "agent"
      : /write|edit|replace|patch|create/i.test(name)
        ? "edit"
        : /bash|shell|command|powershell|terminal/i.test(name)
          ? "shell"
          : /web|browser|fetch|search_web|url|google/i.test(name)
            ? "web"
            : "read";
export function Preview({ src, alt = '', localTarget = '', ...props }) {
  const [gallery, setGallery] = useState(null);
  const [idx, setIdx] = useState(0);
  const [zoomed, setZoomed] = useState(false);
  const imgRef = useRef();
  const dialog = useRef();

  const openGallery = () => {
    const scope = imgRef.current?.closest?.(".thread") || document;
    const nodes = [...scope.querySelectorAll("img[data-gallery-img]")].filter((el) => !el.closest(".missing"));
    const items = nodes.map((el) => ({
      src: el.getAttribute("src") || el.src,
      alt: el.getAttribute("alt") || "",
      target: el.dataset.localTarget || "",
    }));
    const start = Math.max(0, nodes.indexOf(imgRef.current));
    setGallery(items.length ? items : [{ src, alt, target: localTarget }]);
    setIdx(start);
    setZoomed(false);
  };

  useEffect(() => {
    if (!gallery) return;
    const el = dialog.current;
    if (el && !el.open) el.showModal();
    const onKey = (e) => {
      if (e.key === "ArrowLeft") {
        e.preventDefault();
        setIdx((i) => (i - 1 + gallery.length) % gallery.length);
        setZoomed(false);
      } else if (e.key === "ArrowRight") {
        e.preventDefault();
        setIdx((i) => (i + 1) % gallery.length);
        setZoomed(false);
      } else if (e.key === "+" || e.key === "=") {
        setZoomed(true);
      } else if (e.key === "-" || e.key === "0") {
        setZoomed(false);
      }
    };
    addEventListener("keydown", onKey);
    return () => removeEventListener("keydown", onKey);
  }, [gallery]);

  const current = gallery?.[idx];
  const step = (delta) => {
    if (!gallery || gallery.length < 2) return;
    setIdx((i) => (i + delta + gallery.length) % gallery.length);
    setZoomed(false);
  };

  return (
    <>
      <img
        {...props}
        ref={imgRef}
        src={src}
        alt={alt}
        data-gallery-img="1"
        data-local-target={localTarget || undefined}
        title="Click to open gallery"
        tabIndex={0}
        onClick={openGallery}
        onKeyDown={(e) => {
          if (e.key === "Enter" || e.key === " ") {
            e.preventDefault();
            openGallery();
          }
        }}
      />
      {gallery && current && (
        <dialog
          className="imageViewer gallery"
          ref={dialog}
          aria-label="Image gallery"
          onClose={() => setGallery(null)}
          onClick={(e) => {
            if (e.target === dialog.current) dialog.current.close();
          }}
        >
          <div className="galleryBar">
            <span className="galleryCount">
              {idx + 1} / {gallery.length}
            </span>
            <span className="galleryCap ellipsis">{current.alt || baseName(current.target) || "Image"}</span>
            {current.target && (
              <button type="button" className="galBtn" title="Open file" onClick={() => openLocal(current.target, "external")}>
                <ArrowUpRight size={15} />
              </button>
            )}
            {current.target && (
              <button type="button" className="galBtn" title="Show in folder" onClick={() => openLocal(current.target, "reveal")}>
                <FolderOpen size={15} />
              </button>
            )}
            <button type="button" className="galBtn" title={zoomed ? "Fit to screen" : "Zoom 100%"} onClick={() => setZoomed((z) => !z)}>
              {zoomed ? <ZoomOut size={15} /> : <ZoomIn size={15} />}
            </button>
            <button type="button" className="galBtn" aria-label="Close image" onClick={() => dialog.current.close()}>
              <X size={16} />
            </button>
          </div>
          <div className={"galleryStage" + (zoomed ? " zoomed" : "")}>
            {gallery.length > 1 && (
              <button type="button" className="galNav prev" aria-label="Previous image" onClick={() => step(-1)}>
                <ChevronLeft size={22} />
              </button>
            )}
            <img
              src={current.src}
              alt={current.alt}
              className={zoomed ? "zoomed" : ""}
              onClick={() => setZoomed((z) => !z)}
            />
            {gallery.length > 1 && (
              <button type="button" className="galNav next" aria-label="Next image" onClick={() => step(1)}>
                <ChevronRight size={22} />
              </button>
            )}
          </div>
          {gallery.length > 1 && (
            <div className="galleryStrip" role="list">
              {gallery.map((item, i) => (
                <button
                  key={i}
                  type="button"
                  className={"galThumb" + (i === idx ? " active" : "")}
                  title={item.alt || `Image ${i + 1}`}
                  onClick={() => {
                    setIdx(i);
                    setZoomed(false);
                  }}
                >
                  <img src={item.src} alt="" loading="lazy" />
                </button>
              ))}
            </div>
          )}
        </dialog>
      )}
    </>
  );
}
function Pictures({ list }) {
  if (!list?.length) return null;
  return (
    <div className="pictures">
      {list.map((src, i) => (
        <Preview key={i} src={src} loading="lazy" />
      ))}
    </div>
  );
}
export function relative(ms) {
  const n = Math.floor((Date.now() - ms) / 60000);
  return n < 1
    ? "now"
    : n < 60
      ? n + "m"
      : n < 1440
        ? Math.floor(n / 60) + "h"
        : n < 10080
          ? Math.floor(n / 1440) + "d"
          : new Date(ms).toLocaleDateString(undefined, { month: "short", day: "numeric" });
}
export const number = (n) =>
  n >= 1000000 ? +(n / 1000000).toFixed(1) + "M" : n >= 1000 ? +(n / 1000).toFixed(1) + "k" : String(n ?? 0);
export function IconButton({ label, children, ...props }) {
  return (
    <button type="button" className="iconBtn" title={label} aria-label={label} {...props}>
      {children}
    </button>
  );
}
export function Toggle({ value, onChange, label, disabled = false }) {
  return (
    <button
      type="button"
      aria-label={label}
      disabled={disabled}
      role="switch"
      aria-checked={value}
      onClick={() => onChange(!value)}
      className="toggle"
    >
      <span />
    </button>
  );
}
export function Dialog({ title, close, children, wide = false }) {
  const ref = useRef();
  useEffect(() => {
    const dialog = ref.current;
    dialog.showModal();
    dialog.querySelector("[data-focus]")?.focus();
    return () => dialog.close();
  }, []);
  return (
    <dialog
      className={wide ? "wide" : ""}
      ref={ref}
      aria-label={title}
      onCancel={(e) => {
        e.preventDefault();
        close();
      }}
      onClick={(e) => {
        if (e.target === ref.current) close();
      }}
    >
      <div className="dialogBody">
        <header>
          <h2>{title}</h2>
          <IconButton label="Close" onClick={close}>
            <X />
          </IconButton>
        </header>
        {children}
      </div>
    </dialog>
  );
}
export function CopyButton({ value, label = "Copy" }) {
  const [copied, set] = useState(false);
  return (
    <IconButton
      label={copied ? "Copied" : label}
      onClick={async () => {
        // navigator.clipboard is refused by the app's deny-all permission handler; Electron writes it.
        try {
          await api("copy", { text: String(value ?? "") });
          set(true);
          setTimeout(() => set(false), 1600);
        } catch (e) {
          window.dispatchEvent(new CustomEvent("pi:toast", { detail: "Copy failed: " + e.message }));
        }
      }}
    >
      {copied ? <Check /> : <Copy />}
    </IconButton>
  );
}
export const Landscape = memo(function Landscape() {
  const terrain = [
    ["M8 100 Q50 92 70 80 L96 83 L130 62 L164 76 L201 68 L255 92 L350 103", 0.25],
    ["M15 107 L106 96 L150 81 L185 87 L226 73 L246 77 L286 64 L321 83 L352 85 L395 103", 0.52],
    ["M24 109 Q66 103 105 90 Q147 73 202 95 Q252 111 305 89 Q344 83 399 110", 0.95],
  ];
  return (
    <svg viewBox="0 0 420 134" className="landscape" aria-hidden="true">
      <defs>
        <linearGradient id="sun" x2="0" y2="1">
          <stop stopColor="#f6a36b" />
          <stop offset="1" stopColor="#dd6235" />
        </linearGradient>
        <linearGradient id="fade">
          <stop stopColor="white" stopOpacity="0" />
          <stop offset=".19" stopColor="white" />
          <stop offset=".8" stopColor="white" />
          <stop offset="1" stopColor="white" stopOpacity="0" />
        </linearGradient>
        <mask id="veil">
          <rect width="420" height="134" fill="url(#fade)" />
        </mask>
        <clipPath id="land">
          <path d="M0 0H420V109H0Z" />
        </clipPath>
      </defs>
      <g mask="url(#veil)">
        <g clipPath="url(#land)">
          <circle cx="210" cy="75" r="51" fill="url(#sun)" />
          <circle cx="210" cy="75" r="57" stroke="var(--accent)" fill="none" opacity=".42" strokeWidth=".7" />
          {Array.from({ length: 45 }, (_, i) => (
            <line
              key={i}
              x1={210 + 63 * Math.cos(i * 0.0714)}
              y1={75 - 63 * Math.sin(i * 0.0714)}
              x2={210 + (i % 4 ? 66 : 70) * Math.cos(i * 0.0714)}
              y2={75 - (i % 4 ? 66 : 70) * Math.sin(i * 0.0714)}
              stroke="var(--accent)"
              opacity=".45"
            />
          ))}
          {[0, 1, 2, 3, 4, 5].map((i) => (
            <path
              key={i}
              d={`M${i % 2 ? 254 : 68} ${45 + i * 5}h${i % 2 ? 64 : 54}`}
              stroke="var(--accent)"
              strokeWidth=".65"
              opacity=".34"
            />
          ))}
          {terrain.map(([d, opacity], i) => (
            <g key={i}>
              <path d={d + " V115 H0Z"} fill="var(--canvas)" />
              <g opacity={opacity}>
                {Array.from({ length: 16 }, (_, n) => (
                  <path
                    d={d}
                    key={n}
                    transform={`translate(${n * (i === 1 ? 1 : -1.5)} ${n * 2.4})`}
                    stroke="var(--ridge)"
                    fill="none"
                    strokeWidth={n === 0 ? 1.25 : 0.85}
                  />
                ))}
              </g>
            </g>
          ))}
          <path
            d="M106 43q5-1 8 4q3-6 10-6 M122 31q4 0 6 3q2-4 6-4 M294 43q4-1 7 3q2-4 7-4"
            fill="none"
            stroke="var(--ridge)"
            strokeWidth="1.3"
          />
        </g>
        <path
          d="M10 109H410 M72 114h72m16 0h96m22 0h57m-229 5h72m16 0h21m8 0h82m-164 5h60m14 0h46"
          fill="none"
          stroke="var(--ridge)"
          opacity=".6"
        />
      </g>
    </svg>
  );
});
// Where relative paths in replies point: the open session's project folder (set by the app).
export const renderBase = { cwd: "" };
const EXT =
  "md|markdown|txt|log|json|jsonl|csv|tsv|ya?ml|toml|ini|cfg|conf|xml|html?|css|scss|jsx?|tsx?|mjs|cjs|py|ipynb|sh|ps1|bat|cmd|c|cc|cpp|cxx|h|hpp|rs|go|java|kt|cs|lua|gd|tscn|tres|rb|php|sql|db|sqlite|tex|bib|pdf|docx?|xlsx?|pptx?|odt|ods|png|jpe?g|gif|webp|bmp|svg|avif|ico|mp4|mkv|mov|webm|wav|mp3|flac|zip|7z|tar|gz|stl|step|stp|iges?|obj|ply|3mf|fbx|glb|gltf|blend|fcstd|dxf|dwg|gcode|inp|frd|dat|vtk|vtu|vtp|foam|msh|geo|npz|npy|h5|hdf5|mat|m|ino|kicad_pcb|kicad_sch|sch|brd|parquet|feather|pkl|pt|onnx|safetensors|exe|msi";
const ABS_PATH =
  /^(?:file:\/\/\S+|[A-Za-z]:[\\/][^\n]*|\\\\[^\\\s]+\\[^\n]+|\/(?:mnt|home|tmp|usr|opt|srv|var|etc|root|data|workspace|media)\/[^\n]+|~\/[^\n]+)$/;
const REL_PATH = new RegExp(
  String.raw`^(?:\.{1,2}[\\/])?[\w@()+-][\w .@()+-]*(?:[\\/][\w .@()+-]+)*(?:[\\/]|\.(?:` + EXT + String.raw`))(?::\d+(?::\d+)?)?$`,
  "i",
);
const PICTURE = /\.(png|jpe?g|gif|webp|bmp|svg|avif)$/i;
const LOCAL_WEB = /^http:\/\/(localhost|127\.0\.0\.1|\[::1\])(:\d+)?(\/|$)/i;
export const looksLikePath = (s) =>
  typeof s === "string" && s.length < 400 && !/^https?:/i.test(s) && (ABS_PATH.test(s) || REL_PATH.test(s));
const decoded = (s) => {
  try {
    return decodeURI(s);
  } catch {
    return s;
  }
};
const toast = (detail) => window.dispatchEvent(new CustomEvent("pi:toast", { detail }));
export const browse = (url) => window.dispatchEvent(new CustomEvent("pi:browse", { detail: url }));
export const pictureURL = (p) =>
  "pi-file://local/?p=" + encodeURIComponent(p) + "&cwd=" + encodeURIComponent(renderBase.cwd || "");
// Folders open in Explorer; pages, SVG and PDF open in the built-in browser; programs are only revealed.
export async function openLocal(target, how = "open") {
  try {
    const r = await api("openPath", { path: target, cwd: renderBase.cwd, how });
    if (r?.internal) browse(r.internal);
    else if (r?.done === "revealed" && how !== "reveal")
      toast("Shown in Explorer: programs and scripts from a chat are never run directly.");
  } catch (e) {
    toast(String(e?.message || e).replace(/^Error invoking remote method .*?: Error: /, ""));
  }
}
function LocalLink({ target, children }) {
  const go = (how) => (e) => {
    e.preventDefault();
    e.stopPropagation();
    openLocal(target, how);
  };
  return (
    <span className="pathLink">
      <a href="#" title={target} onClick={go("open")}>
        {children}
      </a>
      <button type="button" className="reveal" title="Show in folder" aria-label="Show in folder" onClick={go("reveal")}>
        <FolderOpen size={12} />
      </button>
    </span>
  );
}
function WebLink({ href, children }) {
  return (
    <span className="webLink">
      <a
        href={href}
        title={href}
        onClick={(e) => {
          e.preventDefault();
          api("link", { url: href }).catch((err) => toast(err.message));
        }}
      >
        {children}
        <ArrowUpRight size={12} />
      </a>
      <button
        type="button"
        className="reveal"
        title="Open in the Workspace browser"
        aria-label="Open in the Workspace browser"
        onClick={() => browse(href)}
      >
        <Globe size={12} />
      </button>
    </span>
  );
}
// Keep Windows and WSL paths; no component below puts a non-http(s) URL into an href or src.
const keepUrl = (url) => url;
const mdComponents = {
  a: ({ href = "", children }) => {
    if (/^https:\/\//i.test(href)) return <WebLink href={href}>{children}</WebLink>;
    if (LOCAL_WEB.test(href))
      return (
        <a
          href={href}
          title="Open in the Workspace browser"
          onClick={(e) => {
            e.preventDefault();
            browse(href);
          }}
        >
          {children}
          <Globe size={12} />
        </a>
      );
    const target = decoded(href);
    if (looksLikePath(target)) return <LocalLink target={target}>{children}</LocalLink>;
    return <span>{children}</span>;
  },
  img: ({ src = "", alt }) => {
    const target = decoded(src);
    if (looksLikePath(target) && PICTURE.test(target))
      return (
        <span className="localPicture">
          <Preview
            src={pictureURL(target)}
            alt={alt || ""}
            localTarget={target}
            loading="lazy"
            onError={(e) => e.currentTarget.parentElement.classList.add("missing")}
          />
          <LocalLink target={target}>{alt || baseName(target)}</LocalLink>
        </span>
      );
    if (/^https:\/\//i.test(src)) return <WebLink href={src}>{"Image: " + (alt || baseName(src))}</WebLink>;
    return <span>[{alt || "image"}]</span>;
  },
  code: ({ className, children }) => {
    const text = String(children ?? "");
    if (!className && !text.includes("\n") && looksLikePath(text.trim()))
      return (
        <LocalLink target={text.trim()}>
          <code>{text}</code>
        </LocalLink>
      );
    return <code className={className}>{children}</code>;
  },
  pre: ({ children }) => {
    const code = isValidElement(children) ? children.props : {};
    return (
      <div className="code">
        <header>
          {code.className?.replace("language-", "") || "text"}
          <CopyButton label="Copy code" value={String(code.children || "")} />
        </header>
        <pre>{children}</pre>
      </div>
    );
  },
  table: ({ children }) => (
    <div className="tableWrap">
      <table>{children}</table>
    </div>
  ),
};
export const Rich = memo(function Rich({ text }) {
  return (
    <div className="markdown">
      <Markdown remarkPlugins={[gfm]} components={mdComponents} urlTransform={keepUrl} skipHtml>
        {text}
      </Markdown>
    </div>
  );
});
export function Diff({ text }) {
  return (
    <pre className="diff">
      {text.split("\n").map((s, i) => (
        <span
          key={i}
          className={s.startsWith("+") ? "add" : s.startsWith("-") ? "del" : s.startsWith("@@") ? "hunk" : ""}
        >
          {s + "\n"}
        </span>
      ))}
    </pre>
  );
}
function Tool({ call, result, running }) {
  const name = call?.name || result?.name;
  const Icon = /consult|implement|agent|task/i.test(name || "")
    ? Users
    : /write|edit|replace|patch|create/i.test(name || "")
      ? FilePenLine
      : /bash|shell|command|powershell|terminal/i.test(name || "")
        ? Terminal
        : FileSearch;
  let hint = "";
  try {
    const a = JSON.parse(call.args);
    hint = a.path || a.file_path || a.Path || a.AbsolutePath || a.command || a.CommandLine || a.url || a.query || a.agent || a.pattern || a.description;
  } catch {}
  return (
    <details className={"tool" + (running ? " running" : "")} data-kind={toolKind(name, result?.failed)}>
      <summary>
        <Icon />
        <strong>{name}</strong>
        <span className="ellipsis">{hint}</span>
        {running ? (
          <LoaderCircle className="spin" />
        ) : result?.failed ? (
          <X className="error" />
        ) : result ? (
          <Check className="success" />
        ) : (
          <Clock />
        )}
        <ChevronDown />
      </summary>
      <div>
        {call?.args && <pre>{call.args}</pre>}
        {result?.body &&
          (name === "edit" ? <Diff text={result.body} /> : <pre className="output">{result.body}</pre>)}
        <Pictures list={result?.pictures} />
      </div>
    </details>
  );
}
function Activity({turn}) {
  const [open, setOpen] = useState(false);
  const counts = new Map();
  let failed = 0;
  for (const call of turn.calls) {
    counts.set(call.name, (counts.get(call.name) || 0) + 1);
    if (turn.results.get(call.id)?.failed) failed++;
  }
  return <details className="turnTools" onToggle={e => setOpen(e.currentTarget.open)}>
    <summary><span>{turn.calls.length} tool {turn.calls.length === 1 ? 'call' : 'calls'}</span> · {[...counts].map(([name,n]) => `${name} ×${n}`).join(' · ')}
      {failed > 0 && <b className="error"> · {failed} failed</b>}
    </summary>
    {open && turn.calls.map(c => <Tool key={c.id} call={c} result={turn.results.get(c.id)} />)}
  </details>;
}
export const Transcript = memo(function Transcript({ rows, stream, busy, fork, note, find, status, tools, live, after, recalled }) {
  const [limit, expand] = useState(80);
  const groups = turns(rows, busy);
  let start = find ? 0 : Math.max(0, rows.length - limit);
  while (start > 0 && rows[start].role !== 'user') start--;
  const visible = rows.slice(start);
  const toolIds = new Set(visible.flatMap(r => r.calls || []).map(c => c.id));
  const lastUser = visible.findLast((r) => r.role === "user")?.id;
  let previous = "";
  return (
    <>
      {visible.length < rows.length && (
        <button className="secondary full" onClick={() => expand((n) => n + 120)}>
          Show older messages · {rows.length - visible.length} entries
        </button>
      )}
      {visible.map((row) => {
        const user = row.role === "user";
        const turn = groups.get(row);
        const folded = !find && !turn.running && turn.calls.length > 0;
        const final = turn.end === row && !turn.running;
        const duration = final && elapsed(turn);
        if (folded && !final && row.calls?.length && !row.body && !row.error && !row.images) return null;
        const bodyText = row.body || "";
        const rulesAt = user && !find ? Math.max(bodyText.lastIndexOf("\n\nSupergoal protocol (Pi Desktop runs you in rounds"), bodyText.startsWith("Supergoal round ") ? bodyText.indexOf("\n") : -1) : -1;
        if (
          find &&
          !`${row.body} ${row.calls?.map((c) => c.name + " " + c.args + " " + turn.results.get(c.id)?.body)}`
            .toLowerCase()
            .includes(find.toLowerCase())
        )
          return null;
        if (row.role === "toolResult") return toolIds.has(row.call) ? null : <Tool key={row.id} result={row} />;
        if (row.role === "summary")
          return (
            <details key={row.id} className="summary">
              <summary>Compacted context</summary>
              <Rich text={row.body} />
            </details>
          );
        if (!row.body && !row.calls?.length && !row.error && !row.images) return null;
        let handoff = null;
        if (!user && row.model) {
          if (previous && previous !== row.model)
            handoff = (
              <div className="handoff">
                <span>
                  <b>{row.model}</b> continued from {previous}
                </span>
              </div>
            );
          previous = row.model;
        }
        return (
          <Fragment key={row.id}>
          {handoff}
          {folded && final && <Activity turn={turn} />}
          <article className={user ? "user" : "assistant"} data-vendor={user ? undefined : vendor(row.provider)}>
            {user ? (
              <div className="bubble">
                {rulesAt > 0 ? <>{row.body.startsWith('Supergoal round ') ? row.body.split('.')[0] : row.body.slice(0, rulesAt)}<details className="roundRules">
                  <summary>Supergoal instructions</summary>{row.body.startsWith('Supergoal round ') ? row.body : row.body.slice(rulesAt + 2)}
                </details></> : row.body}
                {row.images > 0 && !row.pictures?.length && <small>{row.images} image attachment(s)</small>}
                <Pictures list={row.pictures} />
                {row.id === lastUser && recalled > 0 && (
                  <span className="recalled" title="Related past work was recalled automatically for this turn">
                    <i />
                    {recalled} {recalled === 1 ? "memory" : "memories"} recalled
                  </span>
                )}
              </div>
            ) : (
              <>
                {(row.body || row.error) && (
                  <div className="byline">
                    <span className={"spark " + (row.provider || "")} />
                    {speaker(row.provider)} <span>{row.model}</span>
                    {row.inference && <span title={`${row.inference.reason} · ${row.inference.ms} ms · ${row.inference.omitted} characters omitted`}>· {row.inference.level} · #{row.inference.step}</span>}
                  </div>
                )}
                {row.body && <Rich text={find ? row.body : row.body.replace(/\n+SUPERGOAL:\s*(DONE|WAIT|BLOCKED|CONTINUE)\b([^\n]*)\s*$/i, (_, state, detail) => `\n\n*${state[0]}${state.slice(1).toLowerCase()}${detail}*`)} />}
                <Pictures list={row.pictures} />
              </>
            )}
            {!folded && row.calls?.map((c) => (
              <Tool key={c.id} call={c} result={turn.results.get(c.id)} running={tools.includes(c.id)} />
            ))}
            {row.error && <p className="warning">{row.error}</p>}
            {(row.body || row.error) && (
              <div className="actions">
                <CopyButton value={row.body} />
                {!user && row.body && (
                  <IconButton label="Save to project memory" onClick={() => note(row.body)}>
                    <NotebookPen />
                  </IconButton>
                )}
                {!busy && !user && row.body && !row.calls?.length && (
                  <IconButton label="Branch here" onClick={() => fork(row.id)}>
                    <GitFork />
                  </IconButton>
                )}
                <small>
                  {new Date(row.timestamp).toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" })}
                  {duration && <time> · Took {duration}</time>}
                  {row.tokens ? " · " + number(row.tokens) + " tokens" : ""}
                </small>
              </div>
            )}
          </article>
          </Fragment>
        );
      })}
      {stream && (
        <article className="assistant live" data-vendor={vendor(live?.provider)} data-lamp="work">
          <div className="byline">
            <span className={"spark " + (live?.provider || "")} />
            {speaker(live?.provider)} <span>{live?.id}</span>
          </div>
          <Rich text={stream} />
        </article>
      )}
      {busy && (
        <div className="busy" data-lamp="work">
          {status || "Working…"}
        </div>
      )}
      {!busy && after}
    </>
  );
});
export function Picker({ title, items, close, placeholder = "Search…", selected, searchHistory = false }) {
  const [q, setQ] = useState(""),
    [pos, setPos] = useState(0),
    [matches, setMatches] = useState([]);
  const list = useRef();
  useEffect(() => {
    if (!searchHistory || q.length < 3) return;
    let active = true;
    const timer = setTimeout(
      () =>
        api("search", { q })
          .then((ids) => {
            if (active) setMatches(ids);
          })
          .catch(() => {}),
      120,
    );
    return () => {
      active = false;
      clearTimeout(timer);
    };
  }, [q, searchHistory]);
  const filtered = items.filter(
    (item) =>
      matches.includes(item.id) ||
      `${item.label} ${item.sub || ""} ${item.keywords || ""}`.toLowerCase().includes(q.toLowerCase()),
  );
  useEffect(() => {
    list.current?.children[pos]?.scrollIntoView({ block: "nearest" });
  }, [pos]);
  function choose(item) {
    if (item) {
      close();
      item.action();
    }
  }
  return (
    <Dialog title={title} close={close}>
      <input
        className="field"
        aria-label={title}
        placeholder={placeholder || "Filter choices…"}
        value={q}
        data-focus
        onChange={(e) => {
          setMatches([]);
          setQ(e.target.value);
          setPos(0);
        }}
        onKeyDown={(e) => {
          if (["ArrowDown", "ArrowUp"].includes(e.key)) {
            e.preventDefault();
            setPos((pos + (e.key === "ArrowDown" ? 1 : -1) + filtered.length) % (filtered.length || 1));
          } else if (e.key === "Enter") {
            e.preventDefault();
            e.stopPropagation();
            choose(filtered[pos]);
          }
        }}
      />
      <div className="options" ref={list}>
        {filtered.map((item, i) => (
          <button className={i === pos ? "hovered" : ""} key={item.id || i} onClick={() => choose(item)}>
            {item.icon ? <item.icon /> : <BookOpen />}
            <span className="ellipsis">
              {item.label}
              {item.sub && <small className="ellipsis">{item.sub}</small>}
            </span>
            {selected === item.id ? <Check className="success" /> : item.hint ? <kbd>{item.hint}</kbd> : null}
          </button>
        ))}
        {!filtered.length && <p className="muted">No matches</p>}
      </div>
      <footer className="pickerFoot">
        <span>↑ ↓ Navigate</span>
        <span>
          <CornerDownLeft /> Select
        </span>
        <span>Esc Close</span>
      </footer>
    </Dialog>
  );
}
