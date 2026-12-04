import { defineCollection } from 'astro:content';
import { glob } from 'astro/loaders';
import { z } from 'astro/zod';

const id = ({ entry }: { entry: string }) => entry.replace(/\\/g, '/').replace(/(\/index)?\.md$/, '');

// One writeup = src/content/writeups/<section>/<slug>/index.md (images sit next to it)
//   machines/<slug>             → /writeups/machines/<slug>/
//   sherlocks/<slug>            → /writeups/sherlocks/<slug>/
//   challenges/<category>/<slug> → /writeups/challenges/<category>/<slug>/
const post = z.object({
    title: z.string(),
    date: z.coerce.date().optional(), // when you solved it; newest first when set
    platform: z.string().optional(), // HTB, THM, PG ...
    season: z.number().optional(), // HTB season number
    os: z.string().optional(), // Linux, Windows ...
    difficulty: z.string().optional(), // Very Easy, Easy, Medium, Hard, Insane
    tags: z.array(z.string()).default([]),
    summary: z.string().optional(),
    category: z.string().optional(), // events: Web, Pwn, …
    status: z.string().optional(), // events: Solved / Partial / Unsolved
    order: z.number().default(0), // position inside the original HackMD note
    draft: z.boolean().default(false),
});

const writeups = defineCollection({
  loader: glob({ pattern: '**/*.md', base: './src/content/writeups', generateId: id }),
  schema: post,
});

// One competition = src/content/events/<event>/index.md (the reflections post), with its
// writeups in src/content/events/<event>/<challenge>/index.md
//   → /events/<event>/  and  /events/<event>/<challenge>/
const events = defineCollection({
  loader: glob({ pattern: '**/*.md', base: './src/content/events', generateId: id }),
  schema: post,
});

// Anything else: src/content/pages/about.md → /about/. Add a file, get a page and a nav link.
const pages = defineCollection({
  loader: glob({ pattern: '**/*.md', base: './src/content/pages', generateId: id }),
  schema: z.object({
    title: z.string(),
    description: z.string().optional(),
    nav: z.boolean().default(true), // show in the top navigation
    tree: z.boolean().default(false), // render sections as a collapsible tree with an explorer sidebar
    order: z.number().default(0),
    draft: z.boolean().default(false),
  }),
});

export const collections = { writeups, events, pages };
