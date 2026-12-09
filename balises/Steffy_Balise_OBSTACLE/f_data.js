// Prepare les donnees pour la page : age du dernier message, silence, usagers proches, journal.
const users = flow.get('users') || {};
const journal = flow.get('journal') || [];
const now = Date.now();
const liste = Object.values(users).map(u => Object.assign({}, u, { age_s: Math.round((now - u.maj) / 1000) }));
liste.sort((a, b) => String(a.usager).localeCompare(String(b.usager)));
liste.forEach(u => {
    u.silencieux = (u.age_s > 10 && u.etat !== 'hors_ligne');
    u.proches = liste
        .filter(o => o.usager !== u.usager && o.zone !== undefined && o.zone === u.zone &&
                     o.etat !== 'hors_ligne' && u.etat !== 'hors_ligne')
        .map(o => o.usager);
});
msg.payload = { maintenant: new Date(now).toISOString(), usagers: liste, journal: journal.slice(-15).reverse() };
msg.headers = { 'Content-Type': 'application/json' };
return msg;
