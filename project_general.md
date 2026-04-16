# Projet 

## 1) Descprition du projet

**Utilisations obligatoires :** 
- les deux moteurs pas-à-pas
- un des capteurs de distance
- un capteur parmi : caméra, micro, l'IMU

idée générale : piloter le robot avec le son. 
Deux possibilités : 
avec l'intensité => détection de la source du bruit, et avancer vers celle-ci
avec la fréquence => plusieurs sources sonores de différentes fréquences, le robot avance vers un son d'une certaine fréquence.

### Algorithme de détection de la direction de la source sonore :
En utilisant les 4 micros en parallèle, on peut trouver la provenance du son : 
Séparation Nord Sud Est Ouest, en fonction de qui reçoit le son en premier on peut trouver la direction

### Capture et traitement du son

### Détection distance
à voir comment ça fonctionne

## 2) Architecture du code / gestion des tâches (RTOS)
4 tâches en parallèle : 
- Acquisition traitement du son : FFT, récupération fréquence ==> donne le go à la tâche du moteur
- Moteur : check le sémaphore donné par l'acquisition ==> se met en mouvement si le go est donné
- Détecteur de distance : nom du module du Time Of Flight VL53 (3 fonctions : start, stop, get_dist) mais à priori toutes les X ms acquisition et comparaison (treshold) avec la distance de sécurité ==> donne le go au régulateur PI
- Régulateur PI : si obstacle détecté, faire du sur-place

Utiliser une FSN => état "écouter", état "avancer", ... 


*italique*

[Un lien](https://example.com)
