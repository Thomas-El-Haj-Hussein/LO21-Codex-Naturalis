#pragma once
#include "player.h"
#include "game.h"

namespace Control {

    using namespace Core;

    class Controller{
        private:
            Game game;
            Player* currentPlayer;
        public:
            Controller(); // Boucle while(inGame()) -> Attendre action, Valider ou Non action, passer le tour au prochain joueur
            // vérifier les conditions d'arrêts de la partie -> etc...

            /*
                TO DO :
                    Valider la position d'une carte en regardant ses voisins (si il en a au moins 1)
                    Vérifier que x + y % 2 == 0 (Sinon au niveau de la grille on serait sur une case impair, impossible de poser en case impair)
                    Vérifier que les voisins n'ont pas Empty dans les coins
            */
            bool canPlaceCard(const Card& card, const Player& player=*currentPlayer);

            /*
                TO DO :
                    Passe de poser une carte à -> piocher une carte
                    Dans Utils créer une class enum Phase (Drawing, Playing)

                    Renvoie true si on doit passer au prochain joueur !
            */
            bool giveNextPhase();
    };
}