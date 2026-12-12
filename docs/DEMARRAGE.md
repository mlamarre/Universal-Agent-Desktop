# Pi Desktop · démarrage rapide (Windows / WSL)

1. **Choisir le bon environnement.** Dans les paramètres (`Ctrl+,`), utilisez Windows pour un projet Windows ou WSL pour retrouver les outils et sessions Linux. Les deux moteurs ont des sessions et des identifiants distincts. Arrêtez les tâches en cours avant de basculer.
2. **Ouvrir un dossier** avec `Ctrl+O`, puis choisir le modèle avec `Ctrl+M`. Pour un modèle local, démarrez son serveur et lancez la détection dans les paramètres. Ne choisissez qu’un dossier de confiance.
3. **Choisir les droits.** Chat répond sans outils. Plan peut inspecter le projet. Code peut aussi modifier des fichiers et exécuter des commandes. Activez les confirmations avant de travailler sur des fichiers précieux. Les commandes s’exécutent avec vos droits système.
4. **Écrire et retrouver.** `Entrée` envoie, `Maj+Entrée` ajoute une ligne. `Ctrl+K` retrouve une session ou une commande, `Ctrl+F` cherche dans le fil, `Ctrl+N` ouvre un nouveau fil, `Ctrl+L` revient à la saisie. `Ctrl+/` affiche l’aide. Pour reprendre un tour interrompu, utilisez `/continue`.

## Travail en plusieurs étapes

Tapez `/supergoal` suivi du résultat souhaité. Vérifiez le dossier, le modèle et le choix du fil. Réglez l’heure d’arrêt et le nombre maximal de tours. Le mode fonctionne en **Code**. Laissez l’application ouverte ; une demande d’autorisation attend votre réponse. L’heure d’arrêt empêche de lancer un nouveau tour, mais ne tue pas un calcul externe déjà lancé. Le bandeau permet de suivre, suspendre ou reprendre la tâche.

Pour une tâche confidentielle, ne sélectionnez pas de modèle de secours externe et laissez les agents parallèles désactivés. Un autre fournisseur peut recevoir du contexte ou du code. Les notes et la mémoire automatique sont consultables dans **Memory** ; supprimer une note ne réécrit pas les conversations passées. Les brouillons et l’historique local ne sont pas un coffre-fort.
