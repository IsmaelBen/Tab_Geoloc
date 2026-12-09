// Range le dernier etat de chaque Tab5 et tient un journal des evenements.
// Tout reste en memoire (aucun historique de trajet, effacé au redemarrage de Node-RED).
const NOMS = { obstacle: 'obstacle proche', signal_perdu: 'signal des balises perdu', batterie_faible: 'batterie faible', hors_ligne: 'hors ligne' };
const GRAVE = { obstacle: 'bad', signal_perdu: 'warn', batterie_faible: 'warn', hors_ligne: 'bad' };

let users = flow.get('users') || {};
let journal = flow.get('journal') || [];

let p = msg.payload;
if (typeof p === 'string') {
    try { p = JSON.parse(p); } catch (e) { return null; }
}
if (typeof p !== 'object' || p === null) { return null; }
const id = String(p.usager || msg.topic.split('/')[2]);
p.usager = id;

function log(type, texte) {
    journal.push({ t: Date.now(), type: type, texte: texte });
    if (journal.length > 60) { journal.shift(); }
}

function paires(us) {
    const l = Object.values(us).filter(u => u.zone !== undefined && u.etat !== 'hors_ligne');
    const r = {};
    for (let i = 0; i < l.length; i++) {
        for (let j = i + 1; j < l.length; j++) {
            if (l[i].zone === l[j].zone) {
                const k = [l[i].usager, l[j].usager].sort().join(' et ');
                r[k] = l[i].zone;
            }
        }
    }
    return r;
}

const avant = users[id];
const paresAvant = paires(users);
const apres = Object.assign({}, avant || {}, p, { maj: Date.now() });
users[id] = apres;

if (!avant) {
    log('info', 'Usager ' + id + ' : connecté');
} else {
    const ea = avant.etat;
    const en = apres.etat;
    if (ea !== en) {
        if (NOMS[en]) {
            log(GRAVE[en], 'Usager ' + id + ' : ' + NOMS[en]);
        } else if (NOMS[ea]) {
            log('ok', 'Usager ' + id + ' : retour à la normale');
        }
    }
    if (avant.zone !== undefined && apres.zone !== undefined && avant.zone !== apres.zone) {
        log('info', 'Usager ' + id + ' : entre en zone ' + apres.zone);
    }
    if (apres.batterie !== undefined && apres.batterie < 20 &&
        (avant.batterie === undefined || avant.batterie >= 20) && en !== 'batterie_faible') {
        log('warn', 'Usager ' + id + ' : batterie faible (' + apres.batterie + ' %)');
    }
}

const paresApres = paires(users);
Object.keys(paresApres).forEach(k => {
    if (!(k in paresAvant)) { log('info', 'Usagers ' + k + ' : dans la même zone (' + paresApres[k] + ')'); }
});
Object.keys(paresAvant).forEach(k => {
    if (!(k in paresApres)) { log('info', 'Usagers ' + k + ' : plus dans la même zone'); }
});

flow.set('users', users);
flow.set('journal', journal);
return null;
