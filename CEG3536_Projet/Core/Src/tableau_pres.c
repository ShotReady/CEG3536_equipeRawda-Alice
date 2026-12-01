/* ---------------------------------------------------------------------------
 * tableau_pres.c — présentation du tableau de bord (CEG 3536, laboratoire 4,
 *                  E3, E4, E8) — SQUELETTE À COMPLÉTER
 * Relie l'état du véhicule (fsm_etat) au LCD, au rétroéclairage et aux huit
 * DEL. Ne lance AUCUNE transaction : lcd_ligne et lcd_couleur ne font que
 * mémoriser la demande, et l'image des DEL est remise au répartiteur du bus
 * de main.c par tableau_image_del (énoncé 4.7, « Répartition des
 * transactions »).
 * Séparé de tableau.c pour que le formatage reste compilable sur hôte.
 * ------------------------------------------------------------------------- */
#include "lab4.h"
#include "fsm.h"
#include "lcd.h"
#include "tableau.h"
#include "trajet.h"

#define RVB_FORT    0xFFu
#define RVB_ETEINT  0x00u
#define TABLEAU_CADENCE_TICKS 10u

static uint32_t     page;           /* PAGE_CONDUITE ou PAGE_CAPTEURS          */
static uint32_t     verrou_actif, verrou_debut;
static env_mesure_t mesure;
static uint8_t      image_del;
static uint32_t     cadence_tableau;

/* [FOURNI] */
void tableau_init(void)
{
    page = PAGE_CONDUITE;
    verrou_actif = 0u;
    mesure.valide = 0u;
    mesure.ta_c10 = 0;
    image_del = 0u;
    cadence_tableau = 0u;
}

/* [FOURNI] */
void tableau_page_basculer(void)
{
    if (page == PAGE_CONDUITE) {
        page = PAGE_CAPTEURS;
    } else if (page == PAGE_CAPTEURS) {
        page = PAGE_TRAJET;
    } else {
        page = PAGE_CONDUITE;
    }
}

/* [FOURNI] */
void tableau_verrou(void)
{
    verrou_actif = 1u;
    verrou_debut = ticks_ms;
}

/* [FOURNI] */
void tableau_env(const env_mesure_t *m)
{
    mesure = *m;
}

/* [FOURNI] */
uint8_t tableau_image_del(void)
{
    return image_del;
}

void tableau_step(void)
{
    const etat_vehicule_t *v = fsm_etat();
    char l1[17], l2[17];

    if (++cadence_tableau < TABLEAU_CADENCE_TICKS) {
        return;
    }
    cadence_tableau = 0u;

    /* [FOURNI] fin du message « VERROU » */
    if (verrou_actif && (ticks_ms - verrou_debut) >= VERROU_MS) {
        verrou_actif = 0u;
    }

    /* [FOURNI] texte : formaté à chaque tick, mais lcd ne réécrit que les
     * caractères qui changent                                                 */
    tableau_formater(v, &mesure, verrou_actif ? PAGE_VERROU : page, l1, l2);
    lcd_ligne(0u, l1);
    lcd_ligne(1u, l2);

    tableau_trajet_definir(trajet_nb_segments(), trajet_total_tours());

    /* [FOURNI] DEL */
    image_del = tableau_del(v);
    if ((v->drapeaux & DRAPEAU_THERMIQUE) != 0u && (v->drapeaux & DRAPEAU_DEFAUT) == 0u
        && v->etat != ETAT_DEFAUT && ((ticks_ms / CLIGNOTEMENT_DEMI_MS) & 1u) != 0u) {
        image_del &= (uint8_t)~DEL_R3;
    }

    /* À COMPLÉTER — rétroéclairage (E3) : la couleur de la DEL active de la
     * Nucleo (rouge, vert ou bleu selon v->etat, comme dans fsm_sorties), et
     * un clignotement à 2 Hz en ARRÊT_URGENCE et en ARRÊT_ÉVÉNEMENT (allumé
     * puis éteint par demi-périodes de CLIGNOTEMENT_DEMI_MS, à partir de
     * ticks_ms). lcd_couleur n'envoie rien si la couleur ne change pas.       */
    uint8_t r = RVB_FORT, vert = RVB_ETEINT, b = RVB_ETEINT;

    if (v->etat == ETAT_MARCHE_AVANT) {
        r = RVB_ETEINT;
        vert = RVB_FORT;
    } else if (v->etat == ETAT_MARCHE_ARRIERE) {
        r = RVB_ETEINT;
        b = RVB_FORT;
    }
    if ((v->etat == ETAT_ARRET_URGENCE || v->etat == ETAT_ARRET_EVENEMENT || v->etat == ETAT_DEFAUT)
        && ((ticks_ms / CLIGNOTEMENT_DEMI_MS) & 1u) != 0u) {
        r = vert = b = RVB_ETEINT;
    }
    lcd_couleur(r, vert, b);
}
