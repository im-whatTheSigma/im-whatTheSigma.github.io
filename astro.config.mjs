import { defineConfig } from 'astro/config';
import vitesseLight from '@shikijs/themes/vitesse-light';

// Code theme: Vitesse Light on a paper-toned plate (see .prose pre in global.css).
// The stock comment grey is too faint on cream, so darken it to stay readable.
const paperCode = JSON.parse(
  JSON.stringify(vitesseLight).replaceAll('"#a0ada0"', '"#7c877c"'),
);
paperCode.name = 'paper-code';

// On GitHub Pages the deploy workflow sets these two, so the same code works
// for both https://<user>.github.io/ and https://<user>.github.io/<repo>/.
export default defineConfig({
  site: process.env.SITE_URL || 'http://localhost:4321',
  base: process.env.BASE_PATH || '/',
  trailingSlash: 'always',
  markdown: {
    shikiConfig: { theme: paperCode, wrap: false },
  },
});
