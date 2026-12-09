// Envoie un ordre a un Tab5 : sonner, arret ou trajet commun.
const ORDRES = { sonner: 'sonner', stop: 'arret', trajet: 'trajet_propose' };
const q = (msg.req && msg.req.query) || {};
const id = String(q.usager || '').replace(/[^0-9A-Za-z_-]/g, '');
const ordre = ORDRES[q.ordre || 'sonner'];
if (!id || !ordre) {
    msg.statusCode = 400;
    msg.payload = 'requete invalide';
    return [null, msg];
}
const journal = flow.get('journal') || [];
journal.push({ t: Date.now(), type: 'cmd', texte: 'Ordre « ' + ordre + ' » envoyé à l\'usager ' + id });
if (journal.length > 60) { journal.shift(); }
flow.set('journal', journal);
msg.payload = 'ok';
return [{ topic: 'tabgeoloc/usager/' + id + '/commande', payload: ordre }, msg];
