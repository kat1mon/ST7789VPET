#pragma once
class Digimon{
    private:
        int species;
        int age;
        int weight;
        int hunger;
        int strength;
        int effort;
        int careMistakes;
        int battlePower;
        double winPercentage;

    public:
        Digimon(int s, int a, int w, int h, int sT, int e, int cM, int bP, double wP){
            species = s;
            age = a;
            weight = w;
            strength = sT;
            effort = e;
            careMistakes = cM;
            battlePower = bP;
            winPercentage = wP;
        }

        // Setters
        void setSpecies(int s) { species = s; }
        void setAge(int a) { age = a; }
        void setWeight(int w) { weight = w; }
        void setHunger(int h) { hunger = h; }
        void setStrength(int s) { strength = s; }
        void setEffort(int e) { effort = e; }
        void setCareMistakes(int c) { careMistakes = c; }
        void setBattlePower(int b) { battlePower = b; }
        void setWinPercentage(double wp) { winPercentage = wp; }

        // Getters
        int getSpecies() { return species; }
        int getAge() { return age; }
        int getWeight() { return weight; }
        int getHunger() { return hunger; }
        int getStrength() { return strength; }
        int getEffort() { return effort; }
        int getCareMistakes() { return careMistakes; }
        int getBattlePower() { return battlePower; }
        double getWinPercentage() { return winPercentage; }

};