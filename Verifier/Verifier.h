#ifndef VERIFIER_H
#define VERIFIER_H

#include "../Config.h"
#include <vector>

class Verifier
{
public:
  static bool verifyAdjList(const std::vector<std::vector<int>> &adj_list, const LubyResult &result);
};



#endif