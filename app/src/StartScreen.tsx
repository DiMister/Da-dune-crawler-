import BootTerminal from "./BootTerminal.tsx";
import type { LinkReading } from "./bootLog.ts";

type StartScreenProps = {
  link: LinkReading;
  onEngage: () => void;
};

export default function StartScreen({ link, onEngage }: StartScreenProps) {
  return (
    <section className="awakening" aria-labelledby="awakening-heading">
      <h2 id="awakening-heading">// AWAKENING</h2>
      <BootTerminal link={link} onEngage={onEngage} />
    </section>
  );
}
