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


### Localisation sonore par corrélation

#### Idée :
Un même son arrive sur deux micros avec un léger décalage temporel ( \Delta t ).
Les signaux sont donc similaires, mais **décalés dans le temps**.
On “glisse” un signal sur l’autre jusqu’à ce qu’ils se superposent le mieux.

#### Principe :
On utilise la **corrélation croisée** pour trouver ce décalage :

$R(\tau) = \sum_n x_1[n] \cdot x_2[n+\tau]$

On teste plusieurs décalages $\tau$
Celui qui maximise $R(\tau)$ donne le meilleur alignement

####  Résultat :

$\Delta t = \frac{\tau_{\text{max}}}{F_s}$

* $F_s$ : fréquence d’échantillonnage


* Marche avec voix, bruit, sons complexes
* Donne le décalage temporel → permet de calculer la direction du son

**Question centrale** : comme les micros sont espacés de 60mm, on a $\Delta_{t_{max}} = 0.178 ms$.
Donc, avec $F_e = 16kHz$, on obtient, en nombre de sample maximum de différence : $N_{max} = \Delta_{t_{max}} * F_e = 2.85$ samples de différence au maximum.
**C'est très insuffisant** => 2 solutions : faire de l'interpolation pour augmenter le nombre de sample (limité), ou **augmenter la fréquence d'échantillonage**. Possible ? trop coûteux en calcul ?



[Voir ici pour plus de documentation](https://dsp.stackexchange.com/questions/74574/understanding-gcc-phat-as-a-feature)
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

### FSN ###
Définir une thread FSN, avec 2 états : IDLE, LOCALISATION
  communique aux autres threads l'info de l'état courant, via un TOPIC. La FSM peut tourner à une fréquence très faible

typedef enum {
    STATE_IDLE,
    STATE_SEARCH,
    STATE_MOVE,
    STATE_AVOID,
    STATE_STOP
} State;
while (1) {
    switch (current_state) {
        case SLEEP:
            // code état idle
            if (audio_amplitude() > TRESHOLD) {
                current_state = STATE_SEARCH;
            }
            break;
        case SEARCH_DIRECTION:
        if (audio_amplitude() < TRESHOLD) {
                current_state = SLEEP;
            } 
            // chercher cible
            if (FINI DE TOURNER) {
                current_state = STATE_MOVE;
            }            
            break;
        case MOVE:
            // avancer
             if (audio_amplitude() < TRESHOLD) {
                current_state = SLEEP;
            } 
            break;
    }
}





## 3) Conversion angle →  nombre de pas moteur

- Pour faire tourner le robot d'un angle donné, on fait tourner les deux roues en sens opposé : une roue avance, l'autre recule.
Le robot tourne alors en son centre.

Si la distance entre les deux roues est notée $L$, alors chaque roue se trouve à une distance : 
$R = \frac{L}{2}$ du centre de rotation.

Lors d'une rotation d'angle $\theta$, chaque roue parcourt donc un arc de cercle : 
$s = R \cdot \theta$

donc :

$s = \frac{L}{2} \cdot \theta$

avec $\theta$ en radians.

![Schéma rotation](../IMAGES/schema_angle_robot.png)


Conversion degrés → radians : 

$\theta_{\text{rad}} = \theta_{\text{deg}} \cdot \frac{\pi}{180}$

On obtient donc :

$s = \frac{L}{2} \cdot \theta_{\text{deg}} \cdot \frac{\pi}{180}$

On sait que :
- un tour de roue correspond à $1000$ steps
- le périmètre des roues vaut environ $13 \text{ cm}$

Le nombre de steps nécessaires vaut donc :

$N_{\text{steps}} = \frac{s}{13/1000}$

Formule finale :

$N_{\text{steps}} =
\frac{\frac{L}{2} \cdot \theta_{\text{deg}} \cdot \frac{\pi}{180}}{13/1000}$

Après mesure à la règle de L sur le robot : $L = 5.35 \text{ cm} $;

On obtient $N_{\text{steps}} = 3.6f$ environ.

C'est cette valeur qu'on utilise ensuite dans le code, c'est la constante qui correspond au define STEPS_PER_DEG.











