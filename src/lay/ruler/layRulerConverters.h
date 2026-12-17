#ifndef HDR_layRulerConverters
#define HDR_layRulerConverters

#include <string>
#include <vector>

#include "layRulerObject.h"
#include "layRulerTemplate.h"
#include "laySnap.h"

namespace lay
{

struct ACConverter
{
  std::string to_string (const lay::angle_constraint_type &m);
  void from_string (const std::string &s, lay::angle_constraint_type &m);
};

struct StyleConverter
{
  std::string to_string (RulerObject::style_type s);
  void from_string (const std::string &s, RulerObject::style_type &style);
};

struct OutlineConverter
{
  std::string to_string (RulerObject::outline_type s);
  void from_string (const std::string &s, RulerObject::outline_type &outline);
};

struct PositionConverter
{
  std::string to_string (RulerObject::position_type p);
  void from_string (const std::string &s, RulerObject::position_type &pos);
};

struct AlignmentConverter
{
  std::string to_string (RulerObject::alignment_type a);
  void from_string (const std::string &s, RulerObject::alignment_type &a);
};

struct RulerModeConverter
{
  std::string to_string (Template::ruler_mode_type a);
  void from_string (const std::string &s, Template::ruler_mode_type &a);
};

struct TemplatesConverter
{
  std::string to_string (const std::vector <Template> &t);
  void from_string (const std::string &s, std::vector <Template> &t);
};

}

#endif
