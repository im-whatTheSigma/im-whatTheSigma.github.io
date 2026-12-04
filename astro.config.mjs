import { defineConfig } from 'astro/config';

// Code theme: VS Code's Dark+ (the default dark editor theme), framed like a
// Carbon window in global.css (.code, .code-bar).

// On GitHub Pages the deploy workflow sets these two, so the same code works
// for both https://<user>.github.io/ and https://<user>.github.io/<repo>/.
export default defineConfig({
  site: process.env.SITE_URL || 'http://localhost:4321',
  base: process.env.BASE_PATH || '/',
  trailingSlash: 'always',
  markdown: {
    shikiConfig: { theme: 'dark-plus', wrap: false },
  },
});
