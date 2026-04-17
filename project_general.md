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
En utilisant les 3 micros en parallèle, on peut trouver la provenance du son : 
<img width="486" height="634" alt="image" src="https://github.com/user-attachments/assets/b2310c01-5f89-4f97-9e0f-a3c93871c2de" />
<img width="1227" height="654" alt="image" src="https://github.com/user-attachments/assets/5dfc4cfb-0f99-42a7-bf0b-dae808c20e04" />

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
