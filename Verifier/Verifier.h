#ifndef VERIFIER_H
#define VERIFIER_H

#include "../Config.h"
#include <vector>

class Verifier
{
public:
  static bool verifyLubyResult(const Edge_list_information &eli, const LubyResult &result);
  static void verifyCsr(const Edge_list_information &eli);
};



#endif