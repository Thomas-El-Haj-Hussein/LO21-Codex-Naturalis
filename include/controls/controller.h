#pragma once
#include "utils.h"
#include "player.h"
#include "game.h"
#include <iostream>
#include <memory>
#include <vector>
#include <cstddef>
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

            enum class SetupState{
                NotStarted,
                InProgress,
                Complete,
                Failed
            };

            Game& game;
            Phase currentPhase;
            bool placementSucceeded;
            SetupState setupState = SetupState::NotStarted;
            struct StarterState{
                std::unique_ptr<Card> identity;
                bool placed = false;
            };
            std::vector<StarterState> starterStates;
            // Gestion de la sélection des objectifs secrets.
            bool choosingObjectives = false;//empêche les joueurs de jouer avant la fin de la sélection.
            std::size_t objectivePlayerIndex = 0;

            std::unique_ptr<ObjectiveCard> firstObjective;
            std::unique_ptr<ObjectiveCard> secondObjective;

            // Conserve la propriété des objectifs choisis pendant la partie.
            std::vector<std::unique_ptr<ObjectiveCard>> chosenObjectives;
            void prepareObjectivesForCurrentPlayer();

        public:
            /**
             * Résultat d'une tentative de progression entre les phases ou les tours.
             */
            enum class PhaseTransitionResult{
                PlacementNotSucceeded,
                DrawingStarted,
                DrawNotConfirmed
            };

            /**
             * Lie le Controller à une partie existante.
             * @param game Partie dont le Controller orchestre les actions.
             * @return Aucun; construit le Controller en phase de placement.
             * @details Initialise la pose comme non réussie; la partie doit rester en vie pendant
             *          toute la durée du Controller.
             */
            explicit Controller(Game& game);
            
            /**
             * Distribue une Starter, deux cartes Ressource et une carte Dorée à chaque joueur,
             * puis mémorise le nom de sa Starter.
             * @return Aucun.
             * @details À appeler après l'ajout de tous les joueurs. Le setup échoue si une pile
             *          ne permet pas de distribuer les cartes requises.
             * @details L'initialisation ne peut être appelée qu'une fois; l'ordre et le nombre
             *          des joueurs doivent rester inchangés après cet appel.
             * @throws std::logic_error si une initialisation a déjà commencé, si une pile est
             *          insuffisante ou si une distribution échoue.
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
             * @param card Carte sélectionnée, identifiée par son identité dans la main.
             * @param player Joueur qui demande la pose; il doit être le joueur actif de Game.
             * @param position Position proposée sur le plateau.
             * @return true si la pose et les mises à jour des coins sont effectuées; false sinon.
             * @details La carte n'est retirée de la main qu'après validation et insertion réussie.
             * @details Tant que la Starter du joueur n'est pas posée, seule cette carte est
             *          autorisée en (0,0), sur un plateau vide, sans vérification de voisinage.
             * @details Une seconde pose est refusée après une première pose réussie dans le même tour.
             * @throws std::logic_error si Game ne contient aucun joueur courant.
             */
            bool placeCard(const Card& card, Player& player, const Vector2i& position);

            /**
             * Avance à la phase suivante uniquement après validation de l'action requise.
             * @return DrawingStarted après une pose réussie; PlacementNotSucceeded si aucune pose
             *         n'a réussi; DrawNotConfirmed si une vraie pioche n'a pas été confirmée.
             * @details Cette méthode ne réalise pas de pioche. Avec les API actuelles du Model,
             *          le tour reste donc en phase Drawing et le joueur actif ne change pas.
             * @throws std::logic_error si Game ne contient aucun joueur courant.
             */
            PhaseTransitionResult giveNextPhase();
    };
}
