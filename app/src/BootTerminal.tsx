import { useEffect, useRef, useState } from "react";
import {
  BOOT_STEPS,
  markInsigniaLine,
  renderBootLog,
  splitBootLog,
  spiritCoda,
  spiritWord,
  type LinkReading,
  type SpiritWord,
} from "./bootLog.ts";

const CHAR_MS = 2;
const OFFER_MS = 1000;

type BootTerminalProps = {
  link: LinkReading;
  onEngage: () => void;
};

function prefersReducedMotion(): boolean {
  return window.matchMedia("(prefers-reduced-motion: reduce)").matches;
}

function nextFrame(): Promise<void> {
  return new Promise((resolve) => {
    requestAnimationFrame(() => resolve());
  });
}

export default function BootTerminal({ link, onEngage }: BootTerminalProps) {
  const [text, setText] = useState(() =>
    prefersReducedMotion() ? renderBootLog(spiritWord(link)) : "",
  );
  const [typing, setTyping] = useState(() => !prefersReducedMotion());
  const [offered, setOffered] = useState(prefersReducedMotion);
  const [spiritOpen, setSpiritOpen] = useState(
    () => prefersReducedMotion() && spiritWord(link) === null,
  );
  const [sealed, setSealed] = useState<SpiritWord | null>(null);
  const linkRef = useRef(link);
  const typingRef = useRef(typing);
  const abridgeRef = useRef(false);
  const logRef = useRef<HTMLDivElement>(null);
  const pinnedRef = useRef(true);
  const engageRef = useRef<HTMLButtonElement>(null);
  const incoming = spiritOpen ? spiritWord(link) : null;
  if (incoming && sealed === null) setSealed(incoming);
  const visible = sealed ? renderBootLog(sealed) : text;

  useEffect(() => {
    linkRef.current = link;
    typingRef.current = typing;
  }, [link, typing]);

  useEffect(() => {
    const node = logRef.current;
    if (!node) return;
    const box = node;

    function onScroll() {
      const gap = box.scrollHeight - box.scrollTop - box.clientHeight;
      const pinned = gap < 8;
      pinnedRef.current = pinned;
      box.classList.toggle("is-raised", !pinned);
    }

    node.addEventListener("scroll", onScroll, { passive: true });
    return () => node.removeEventListener("scroll", onScroll);
  }, []);

  useEffect(() => {
    const node = logRef.current;
    if (!node || !pinnedRef.current) return;
    node.scrollTop = node.scrollHeight;
  }, [visible]);

  useEffect(() => {
    if (prefersReducedMotion()) return;
    const timer = window.setTimeout(() => setOffered(true), OFFER_MS);
    return () => window.clearTimeout(timer);
  }, []);

  useEffect(() => {
    if (prefersReducedMotion()) return;

    let cancelled = false;
    let output = "";

    function publish(value: string) {
      if (cancelled) return;
      output = value;
      setText(value);
    }

    function finishEarly() {
      if (cancelled) return;
      const word = spiritWord(linkRef.current);
      publish(renderBootLog(word));
      setTyping(false);
      setSpiritOpen(word === null);
      setOffered(true);
    }

    async function writeText(chunk: string, block: boolean) {
      if (cancelled) return;
      const base = output;
      if (block) {
        publish(base + chunk);
        return;
      }
      let index = 0;
      let carried = 0;
      let last = performance.now();
      while (index < chunk.length) {
        if (cancelled || abridgeRef.current) return;
        await nextFrame();
        if (cancelled || abridgeRef.current) return;
        const now = performance.now();
        carried += Math.min(now - last, 32);
        last = now;
        const count = Math.floor(carried / CHAR_MS);
        if (count <= 0) continue;
        const take = Math.min(count, chunk.length - index);
        carried -= take * CHAR_MS;
        index += take;
        publish(base + chunk.slice(0, index));
      }
    }

    async function pause(ms: number) {
      const start = performance.now();
      while (performance.now() - start < ms) {
        if (cancelled || abridgeRef.current) return;
        await nextFrame();
      }
    }

    async function play() {
      for (const step of BOOT_STEPS) {
        if (cancelled) return;
        if (abridgeRef.current) {
          finishEarly();
          return;
        }
        if (step.op === "pause") {
          await pause(step.ms);
          continue;
        }
        if (step.op === "wait-spirit") {
          while (!cancelled && !abridgeRef.current && spiritWord(linkRef.current) === null) {
            await nextFrame();
          }
          continue;
        }
        if (step.op === "spirit-word") {
          const word = spiritWord(linkRef.current);
          if (word) await writeText(word, true);
          continue;
        }
        if (step.op === "spirit-coda") {
          const word = spiritWord(linkRef.current);
          if (word) await writeText(spiritCoda(word), true);
          continue;
        }
        if (step.op === "insignia-line") {
          await writeText(markInsigniaLine(step.text), true);
          await nextFrame();
          continue;
        }
        await writeText(step.text, step.block === true);
      }
      if (cancelled) return;
      if (abridgeRef.current) {
        finishEarly();
        return;
      }
      setTyping(false);
    }

    void play();

    return () => {
      cancelled = true;
    };
  }, []);

  useEffect(() => {
    function onKey(event: KeyboardEvent) {
      if (event.key !== "Enter" && event.key !== "Escape") return;
      if (!typingRef.current) return;
      event.preventDefault();
      event.stopPropagation();
      abridgeRef.current = true;
    }
    window.addEventListener("keydown", onKey, true);
    return () => window.removeEventListener("keydown", onKey, true);
  }, []);

  useEffect(() => {
    if (!offered) return;
    engageRef.current?.focus();
  }, [offered]);

  function abridge() {
    abridgeRef.current = true;
  }

  const cursor = typing ? <span className="boot-cursor" /> : null;
  const log = splitBootLog(visible).map((span, index) => {
    const key = `${index}-${span.text.length}`;
    if (span.insignia) {
      return (
        <span key={key} className="boot-insignia-line">
          {span.text}
        </span>
      );
    }
    if (!span.shine) {
      return (
        <span key={key} className="boot-plain">
          {span.text}
        </span>
      );
    }
    return (
      <span key={key} className="boot-shine">
        {span.text}
      </span>
    );
  });

  return (
    <div className="boot-shell">
      <div className={`boot-panel${typing ? " is-typing" : ""}`} onClick={abridge}>
        <div className="boot-rail" aria-hidden="true">
          <span className="boot-lamp" />
          <p className="boot-title">VOX.MORTIS//COGITATOR</p>
          <span className="boot-chan">CH·01</span>
        </div>
        <div className="boot-well">
          <div ref={logRef} className="boot-scroll" aria-hidden="true">
            <pre className="boot-log">{log}{cursor}</pre>
          </div>
          {offered ? (
            <button
              ref={engageRef}
              type="button"
              className="boot-prompt"
              onClick={(event) => {
                event.stopPropagation();
                onEngage();
              }}
              aria-label="Open drive controls"
            >
              <span className="boot-prompt-sigil" aria-hidden="true">
                $
              </span>
              <span className="boot-prompt-word">engage?</span>
              <span className="boot-cursor" aria-hidden="true" />
              <span className="boot-prompt-yes">YES</span>
            </button>
          ) : (
            <div className="boot-foot" aria-hidden="true">
              <span>RITE</span>
              <span className="boot-meter">
                <span />
                <span />
                <span />
                <span />
                <span />
                <span />
                <span />
                <span />
              </span>
              <span>SKR-01</span>
            </div>
          )}
        </div>
      </div>
    </div>
  );
}
