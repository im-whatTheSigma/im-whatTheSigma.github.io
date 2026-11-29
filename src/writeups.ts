import { getCollection, type CollectionEntry } from 'astro:content';

export type Writeup = CollectionEntry<'writeups'>;

export const SECTIONS = [
  { id: 'machines', title: 'Machines', blurb: 'Full boxes, user to root.' },
  { id: 'sherlocks', title: 'Sherlocks', blurb: 'Blue-team investigations, question by question.' },
  { id: 'challenges', title: 'Challenges', blurb: 'Single-flag CTF challenges by category.' },
  { id: 'events', title: 'Events', blurb: 'CTF competitions: writeups and how it went.' },
] as const;

export type SectionId = (typeof SECTIONS)[number]['id'];

const CATEGORY_NAMES: Record<string, string> = {
  pwn: 'Pwn',
  crypto: 'Crypto',
  reverse: 'Reverse',
  web: 'Web',
  forensics: 'Forensics',
  coding: 'Coding',
  osint: 'OSINT',
  misc: 'Misc',
};
const CATEGORY_ORDER = Object.keys(CATEGORY_NAMES);

export const sectionOf = (e: Writeup) => e.id.split('/')[0] as SectionId;

/** events/golden-shield-2026/ezerb → "golden-shield-2026"; undefined elsewhere */
export const eventOf = (e: Writeup) => (sectionOf(e) === 'events' ? e.id.split('/')[1] : undefined);

/** challenges/pwn/foo → "pwn"; undefined for machines and sherlocks */
export const categoryOf = (e: Writeup) => (sectionOf(e) === 'challenges' ? e.id.split('/')[1] : undefined);

export const categoryName = (c: string) => CATEGORY_NAMES[c] ?? c.charAt(0).toUpperCase() + c.slice(1);

/** The small label line above a title: HTB, Season 12, Linux, Medium */
export function labels(e: Writeup): string[] {
  const { platform, season, os, difficulty, category, status } = e.data;
  const section = sectionOf(e);
  const cat = categoryOf(e);
  return [
    platform,
    section === 'sherlocks' ? 'Sherlock' : undefined,
    cat ? categoryName(cat) : category,
    season ? `Season ${season}` : undefined,
    os,
    difficulty,
    status,
  ].filter((x): x is string => Boolean(x));
}

const DIFF = ['very easy', 'easy', 'medium', 'hard', 'insane'];
const diffRank = (e: Writeup) => {
  const i = DIFF.indexOf((e.data.difficulty ?? '').toLowerCase());
  return i < 0 ? 99 : i;
};

function compare(a: Writeup, b: Writeup) {
  // within one event: the reflections post first, then the order set on each writeup
  if (eventOf(a) && eventOf(a) === eventOf(b)) return a.data.order - b.data.order;
  // dated posts first, newest on top
  const da = a.data.date?.valueOf() ?? 0;
  const db = b.data.date?.valueOf() ?? 0;
  if (da !== db) return db - da;
  // then newest season, then the order they had in the notes
  const sa = a.data.season ?? 0;
  const sb = b.data.season ?? 0;
  if (sa !== sb) return sb - sa;
  if (sectionOf(a) !== 'machines' && diffRank(a) !== diffRank(b)) return diffRank(a) - diffRank(b);
  return a.data.order - b.data.order;
}

/** Published writeups. Drafts show up in `npm run dev` only. */
export async function getWriteups(section?: SectionId) {
  const all = await getCollection('writeups', ({ data }) => import.meta.env.DEV || !data.draft);
  return all.filter((e) => !section || sectionOf(e) === section).sort(compare);
}

export interface Group {
  id: string;
  title: string;
  href?: string;
  entries: Writeup[];
}

/** Challenges grouped by category, in a fixed category order. */
export function byCategory(entries: Writeup[]): Group[] {
  const cats = [...new Set(entries.map((e) => categoryOf(e) ?? 'misc'))].sort((a, b) => {
    const ia = CATEGORY_ORDER.indexOf(a);
    const ib = CATEGORY_ORDER.indexOf(b);
    return (ia < 0 ? 99 : ia) - (ib < 0 ? 99 : ib) || a.localeCompare(b);
  });
  return cats.map((c) => ({
    id: c,
    title: categoryName(c),
    entries: entries.filter((e) => (categoryOf(e) ?? 'misc') === c),
  }));
}

/** Events grouped by competition; the group is titled by the event's overview post. */
export function byEvent(entries: Writeup[]): Group[] {
  const ids = [...new Set(entries.map((e) => eventOf(e) ?? 'other'))];
  return ids.map((id) => {
    const list = entries.filter((e) => (eventOf(e) ?? 'other') === id);
    const overview = list.find((e) => e.id.split('/').length === 2);
    return { id, title: overview?.data.platform ?? overview?.data.title ?? id, entries: list };
  });
}

export async function getPages() {
  const all = await getCollection('pages', ({ data }) => import.meta.env.DEV || !data.draft);
  return all.sort((a, b) => a.data.order - b.data.order || a.data.title.localeCompare(b.data.title));
}
