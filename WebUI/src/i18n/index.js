import es from './es.js';
import en from './en.js';

const DICTS = { es, en };
let currentLocale = 'es';

export function getLocale() {
  if (typeof localStorage !== 'undefined') {
    const saved = localStorage.getItem('abdrjv880.locale');
    if (saved === 'es' || saved === 'en') currentLocale = saved;
  }
  return currentLocale;
}

export function initI18n(locale) {
  currentLocale = locale === 'en' ? 'en' : 'es';
  if (typeof localStorage !== 'undefined') localStorage.setItem('abdrjv880.locale', currentLocale);
  if (typeof document !== 'undefined' && document.documentElement) document.documentElement.lang = currentLocale;
  return currentLocale;
}

export function t(pathKey) {
  const parts = String(pathKey || '').split('.');
  let cur = DICTS[currentLocale] || es;
  for (const p of parts) {
    if (cur && typeof cur === 'object' && p in cur) cur = cur[p];
    else { cur = null; break; }
  }
  return typeof cur === 'string' ? cur : pathKey;
}
