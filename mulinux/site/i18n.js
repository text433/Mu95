// In place of lib/i18n.js of the site: also Latvian and Russian. A text without a translation is shown in English.
// The language is shared with the game by the cookie mu_lang.
const en = require('../locales/en.json');
const own = (catalog) => ({ ...en, ...catalog });
const catalogs = { es: require('../locales/es.json'), en, pt: require('../locales/pt.json'), uk: require('../locales/uk.json'), lv: own(require('../locales/lv.json')), ru: own(require('../locales/ru.json')) };
const locales = { es: 'es-ES', en: 'en-US', pt: 'pt-BR', uk: 'uk-UA', lv: 'lv-LV', ru: 'ru-RU' };
const shared = ['en', 'lv', 'ru'];
function translator(language) {
  const catalog = catalogs[language] || catalogs.es;
  return (value) => {
    if (value == null) return '';
    const text = String(value);
    const key = text.replace(/\s+/g, ' ').trim();
    return Object.hasOwn(catalog, key) ? catalog[key] : text;
  };
}
function resolveLanguage(req, defaultLanguage) {
  if (req.path.startsWith('/admin')) return defaultLanguage;
  if (req.method === 'GET' && typeof req.query.lang === 'string' && Object.hasOwn(locales, req.query.lang)) {
    const chosen = req.query.lang;
    req.session.language = chosen;
    // The page of the game reads and writes this cookie too, so it is not httpOnly.
    if (shared.includes(chosen)) req.res.cookie('mu_lang', chosen, { path: '/', maxAge: 31536000000, sameSite: 'lax', secure: req.secure });
    return chosen;
  }
  const cookie = /(?:^|;\s*)mu_lang=(en|lv|ru)(?:;|$)/.exec(req.headers.cookie || '');
  if (cookie) return cookie[1];
  if (Object.hasOwn(locales, req.session.language)) return req.session.language;
  // The language of the phone, as in the game.
  const wanted = req.acceptsLanguages('en', 'lv', 'ru');
  return wanted === 'lv' || wanted === 'ru' ? wanted : defaultLanguage;
}
function registerCatalogs(app) {
  app.get('/locales/:language.js', (req, res) => {
    if (!Object.hasOwn(catalogs, req.params.language)) return res.sendStatus(404);
    res.type('application/javascript').set('Cache-Control', 'no-cache').send(`window.MuText.catalog = ${JSON.stringify(catalogs[req.params.language]).replace(/</g, '\\u003c')};`);
  });
}
module.exports = { translator, locales, registerCatalogs, resolveLanguage };
