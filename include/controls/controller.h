#pragma once
#include "utils.h"
#include "player.h"
#include "game.h"
#include <iostream>

namespace Control {

    using namespace Core;
    using Utils::Vector2i;

    /*
        Enum class Phase :
            Distribuer les cartes aux joueurs depuis les Piles
            Rappel : 2 Cartes Objectives, 1 Carte Starter, 1 Carte Ressource, 1 Carte Dorure

            1er TOUR -> Selectionne un objectif parmis deux qui devient ton objectif secret /!\ QUAND IL JOUE UN OBJECTIF (secret) l'autre doit être détruit !
                     -> Ensuite OBLIGER DE POSER son Starter en (0,0)
                     -> Flip peut être fait à n'importe quel moment, Flip <numéro carte> appelé au niveau de la carte la méthode Flip()
                     -> Ensuite piocher (déroulement normal)
            Quand tout le monde a fini son 1er tour,
                    -> Phase Normal

            Donc idéalement le Controller sait qui est le joueur courant, mais doit aussi savoir le numéro du Tour global
    */
    class Controller{
        private:
            enum class Phase{
                Playing,
                Drawing
            };

            Game& game;
            Phase currentPhase;

        public:
            /**
             * Lie le Controller à une partie existante.
             * @param game Partie dont le Controller orchestre les actions.
             * @details La partie doit rester en vie pendant toute la durée du Controller.
             */
            explicit Controller(Game& game);
            
            /*
                Appeler dès qu'on a tous les joueurs.
            */
            void setupGame();

            /**
             * @brief Reçoit un message d'input à traiter dans le Controller
             * Se référer à Input parseCommand et la struct Request
             * /!\ Doit être implémenter
             * @param r 
             */
            void inform(Request r);
            /**
             * Vérifie les règles géométriques de pose sans modifier le joueur ni le plateau.
             * @param card Carte candidate, qui doit être une RessourceCard ou une classe dérivée.
             * @param player Joueur dont le plateau est vérifié.
             * @param position Position proposée sur le plateau.
             * @return true si la position et tous les coins concernés autorisent la pose.
             */
            bool canPlaceCard(const Card& card, Player& player, const Vector2i& position);

            /**
             * Pose une carte de la main du joueur courant et offusque les coins voisins concernés.
             * @param card Carte sélectionnée, identifiée dans la main par son nom.
             * @param player Joueur qui demande la pose; il doit être le joueur actif de Game.
             * @param position Position proposée sur le plateau.
             * @return true si la pose et les mises à jour des coins sont effectuées; false sinon.
             * @details La carte n'est retirée de la main qu'après validation et insertion réussie.
             * @throws std::logic_error si Game ne contient aucun joueur courant.
             */
            bool placeCard(const Card& card, Player& player, const Vector2i& position);

            /**
             * Passe de la phase de pose à celle de pioche, puis au joueur suivant.
             * @return false après le passage à la phase de pioche; true après le changement de joueur.
             * @details À appeler après l'action de la phase; cette méthode ne pioche pas elle-même.
             * @throws std::logic_error si Game ne contient aucun joueur courant.
             */
            bool giveNextPhase();
    };
}
