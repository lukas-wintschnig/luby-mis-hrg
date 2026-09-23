#ifndef CONFIG_H
#define CONFIG_H

struct Hyperparameters {
  int n{500};
  float alpha{0.75f};
  float T{0.0f};
  float deg{10.0f};
  
  int rseed{12};
  int aseed{130};
  int sseed{1400};
};

#endif