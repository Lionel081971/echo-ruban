# Écho Ruban — tape delay stéréo VST3

Tape delay stéréo avec saturation lampe, durée automatisable, wow/flutter, gel, reverse, ping-pong et glitch.

## Compiler sans rien installer (GitHub)

1. Crée un compte gratuit sur github.com, puis un nouveau dépôt (« New repository »).
2. Dans le dépôt : « Add file » > « Upload files », et glisse-y tout le contenu de ce dossier (y compris le dossier caché `.github`). Valide (« Commit »).
3. Onglet « Actions » : la compilation démarre toute seule (5 à 10 minutes).
4. Quand c'est vert, ouvre l'exécution, descends à « Artifacts » et télécharge la version de ton système :
   `EchoRuban-windows-latest` ou `EchoRuban-macos-latest`.

## Installer

- **Windows** : copie le dossier `Echo Ruban.vst3` dans `C:\Program Files\Common Files\VST3`.
- **Mac** : copie `Echo Ruban.vst3` dans `/Library/Audio/Plug-Ins/VST3`, puis dans le Terminal :
  `xattr -cr "/Library/Audio/Plug-Ins/VST3/Echo Ruban.vst3"`

Dans Cubase : Studio > Gestion des plug-ins VST > Mettre à jour (ou relance Cubase). Le plugin est dans la catégorie Delay.

## Automatiser la durée

1. Insère le plugin sur une piste (ou une piste FX).
2. Active le bouton **W** (Write) de la piste.
3. Lance la lecture et tourne le gros bouton DURÉE : le mouvement est enregistré.
4. Coupe **W**, active **R** (Read) : l'automation est rejouée à chaque lecture.

Tous les boutons et interrupteurs sont automatisables de la même façon.

## Les fonctions

- **Durée** : 20 ms à 1,5 s. Les changements de durée glissent comme sur une vraie bande (le pitch bouge).
- **Feedback** : jusqu'à 110 % (auto-oscillation contrôlée par la saturation).
- **Lampe** : saturation asymétrique dans la boucle, les répétitions se réchauffent.
- **Ton** : assombrit les répétitions.
- **Wow** : instabilité de la bande (lente + rapide).
- **Grain** : souffle de bande.
- **Chaos** : intensité du glitch.
- **Ping-pong** : les répétitions rebondissent de gauche à droite.
- **Gel** : la boucle se fige et tient indéfiniment.
- **Reverse** : répétitions à l'envers.
- **Glitch** : événements aléatoires (plongée type arrêt de bande, sauts de durée, micro-gels, rafales de feedback).

Double-clic sur un bouton : retour à la valeur par défaut.
