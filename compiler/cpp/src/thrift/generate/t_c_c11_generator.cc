/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements. See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership. The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License. You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied. See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <functional>

#include "thrift/generate/t_c_c11_generator.h"
#include "thrift/parse/t_list.h"
#include "thrift/parse/t_set.h"
#include "thrift/parse/t_map.h"
#include "thrift/platform.h"
#include "thrift/version.h"

using std::map;
using std::ofstream;
using std::ostringstream;
using std::set;
using std::string;
using std::stringstream;
using std::vector;

/* ------------------------------------------------------------------ */
/* Helpers                                                             */
/* ------------------------------------------------------------------ */

string t_c_c11_generator::to_upper(const string& in) {
  string result = in;
  for (size_t i = 0; i < result.size(); ++i) {
    result[i] = static_cast<char>(toupper(static_cast<unsigned char>(result[i])));
  }
  for (size_t i = 0; i < result.size(); ++i) {
    if (!isalnum(static_cast<unsigned char>(result[i]))) {
      result[i] = '_';
    }
  }
  return result;
}

string t_c_c11_generator::to_snake_case(const string& in) {
  string result;
  for (size_t i = 0; i < in.size(); ++i) {
    if (isupper(static_cast<unsigned char>(in[i])) && i > 0) {
      result += '_';
    }
    result += static_cast<char>(tolower(static_cast<unsigned char>(in[i])));
  }
  return result;
}

string t_c_c11_generator::get_include_path(const string& program_name) {
  return program_name + ".h";
}

void t_c_c11_generator::collect_includes_for_type(t_type* ttype) {
  ttype = get_true_type(ttype);
  t_program* program = ttype->get_program();

  if (program != nullptr && program != program_) {
    string inc = get_include_path(program->get_name());
    includes_.insert(inc);
  }

  if (ttype->is_list()) {
    t_type* elem = static_cast<t_list*>(ttype)->get_elem_type();
    collect_includes_for_type(elem);
  }
  else if (ttype->is_set()) {
    t_type* elem = static_cast<t_set*>(ttype)->get_elem_type();
    collect_includes_for_type(elem);
  }
  else if (ttype->is_map()) {
    t_map* tmap = static_cast<t_map*>(ttype);
    collect_includes_for_type(tmap->get_key_type());
    collect_includes_for_type(tmap->get_val_type());
  }
}

void t_c_c11_generator::collect_all_includes() {
  const t_program* prog = get_program();

  for (auto it = prog->get_typedefs().begin(); it != prog->get_typedefs().end(); ++it) {
    collect_includes_for_type((*it)->get_type());
  }
  for (auto it = prog->get_consts().begin(); it != prog->get_consts().end(); ++it) {
    collect_includes_for_type((*it)->get_type());
  }
  for (auto it = prog->get_structs().begin(); it != prog->get_structs().end(); ++it) {
    for (auto fit = (*it)->get_members().begin(); fit != (*it)->get_members().end(); ++fit) {
      collect_includes_for_type((*fit)->get_type());
    }
  }
  for (auto it = prog->get_xceptions().begin(); it != prog->get_xceptions().end(); ++it) {
    for (auto fit = (*it)->get_members().begin(); fit != (*it)->get_members().end(); ++fit) {
      collect_includes_for_type((*fit)->get_type());
    }
  }
  for (auto it = prog->get_services().begin(); it != prog->get_services().end(); ++it) {
    for (auto sit = (*it)->get_functions().begin(); sit != (*it)->get_functions().end(); ++sit) {
      collect_includes_for_type((*sit)->get_returntype());
      for (auto fit = (*sit)->get_arglist()->get_members().begin();
           fit != (*sit)->get_arglist()->get_members().end(); ++fit) {
        collect_includes_for_type((*fit)->get_type());
      }
      for (auto fit = (*sit)->get_xceptions()->get_members().begin();
           fit != (*sit)->get_xceptions()->get_members().end(); ++fit) {
        collect_includes_for_type((*fit)->get_type());
      }
    }
  }
}

/* ------------------------------------------------------------------ */
/* Container typedefs                                                  */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::emit_container_typedefs(ostream& out) {
  set<string> emitted;

  // Helper: emit a container typedef and recurse
  std::function<void(t_type*)> do_emit;
  do_emit = [&](t_type* ct) {
    ct = get_true_type(ct);
    if (ct->is_list() || ct->is_set()) {
      string name = c_c11_type_name(ct);
      // Sanitize for set key
      string key = name;
      for (size_t i = 0; i < key.size(); ++i) {
        if (!isalnum((unsigned char)key[i]) && key[i] != '_') key[i] = '_';
      }
      if (emitted.count(key)) return;
      emitted.insert(key);
      out << "typedef struct { int _unused; } " << key << ";" << '\n';
      do_emit(static_cast<t_list*>(ct)->get_elem_type());
    }
    else if (ct->is_map()) {
      t_map* mp = static_cast<t_map*>(ct);
      string name = c_c11_type_name(ct);
      string key = name;
      for (size_t i = 0; i < key.size(); ++i) {
        if (!isalnum((unsigned char)key[i]) && key[i] != '_') key[i] = '_';
      }
      if (emitted.count(key)) return;
      emitted.insert(key);
      out << "typedef struct { int _unused; } " << key << ";" << '\n';
      do_emit(mp->get_key_type());
      do_emit(mp->get_val_type());
    }
  };

  const t_program* prog = get_program();

  // Emit typedefs for typedefs
  for (auto it = prog->get_typedefs().begin(); it != prog->get_typedefs().end(); ++it) {
    do_emit((*it)->get_type());
  }
  // Emit typedefs for struct members
  for (auto it = prog->get_structs().begin(); it != prog->get_structs().end(); ++it) {
    for (auto fit = (*it)->get_members().begin(); fit != (*it)->get_members().end(); ++fit) {
      do_emit((*fit)->get_type());
    }
  }
  // Emit typedefs for xception members
  for (auto it = prog->get_xceptions().begin(); it != prog->get_xceptions().end(); ++it) {
    for (auto fit = (*it)->get_members().begin(); fit != (*it)->get_members().end(); ++fit) {
      do_emit((*fit)->get_type());
    }
  }
  // Emit typedefs for service argument/return types
  for (auto it = prog->get_services().begin(); it != prog->get_services().end(); ++it) {
    for (auto sit = (*it)->get_functions().begin(); sit != (*it)->get_functions().end(); ++sit) {
      do_emit((*sit)->get_returntype());
      if ((*sit)->get_arglist() != nullptr) {
        for (auto fit = (*sit)->get_arglist()->get_members().begin();
             fit != (*sit)->get_arglist()->get_members().end(); ++fit) {
          do_emit((*fit)->get_type());
        }
      }
      if ((*sit)->get_xceptions() != nullptr) {
        for (auto fit = (*sit)->get_xceptions()->get_members().begin();
             fit != (*sit)->get_xceptions()->get_members().end(); ++fit) {
          do_emit((*fit)->get_type());
        }
      }
    }
  }
}

void t_c_c11_generator::emit_struct_fwd_decls(ostream& out) {
  const t_program* prog = get_program();
  for (auto it = prog->get_structs().begin(); it != prog->get_structs().end(); ++it) {
    t_struct* tstruct = *it;
    string type_name = to_snake_case(tstruct->get_name()) + "_t";
    out << "typedef struct " << type_name << " " << type_name << ";" << '\n';
  }
  for (auto it = prog->get_xceptions().begin(); it != prog->get_xceptions().end(); ++it) {
    t_struct* txception = *it;
    string type_name = to_snake_case(txception->get_name()) + "_t";
    out << "typedef struct " << type_name << " " << type_name << ";" << '\n';
  }
  out << '\n';
}

void t_c_c11_generator::emit_enums(ostream& out) {
  const t_program* prog = get_program();
  for (auto it = prog->get_enums().begin(); it != prog->get_enums().end(); ++it) {
    render_enum_definition(out, *it);
  }
}

void t_c_c11_generator::emit_all_map_elem_structs(ostream& out) {
  set<string> emitted;

  // Helper: get the type to use in a map element struct field.
  // For struct/xception types, use a pointer to avoid needing the full definition.
  auto make_elem_type = [&](t_type* ttype) -> string {
    ttype = get_true_type(ttype);
    string tn = c_c11_type_name(ttype);
    if (ttype->is_struct() || ttype->is_xception()) {
      return tn + "*";
    }
    return tn;
  };

  // Collect all map types from all places
  std::function<void(t_type*)> emit_maps;
  emit_maps = [&](t_type* ttype) {
    ttype = get_true_type(ttype);
    if (ttype->is_map()) {
      t_map* mp = static_cast<t_map*>(ttype);
      string kn = make_elem_type(mp->get_key_type());
      string vn = make_elem_type(mp->get_val_type());
      string safe_kn = kn, safe_vn = vn;
      for (size_t j = 0; j < safe_kn.size(); ++j) if (safe_kn[j] == '*') safe_kn[j] = '_';
      for (size_t j = 0; j < safe_vn.size(); ++j) if (safe_vn[j] == '*') safe_vn[j] = '_';
      string elem_name = "map_" + safe_kn + "_" + safe_vn + "_element_t";
      if (emitted.count(elem_name)) return;
      emitted.insert(elem_name);
      string guard = "THRIFT_C_C11_MAP_ELEM_" + to_upper(elem_name) + "_DEFINED";
      out << "#ifndef " << guard << '\n';
      out << "typedef struct " << elem_name << " {" << '\n';
      out << "    " << kn << " key;" << '\n';
      out << "    " << vn << " value;" << '\n';
      out << "} " << elem_name << ";" << '\n';
      out << "#endif /* " << guard << " */" << '\n';
      out << '\n';
    }
    else if (ttype->is_list() || ttype->is_set()) {
      emit_maps(static_cast<t_list*>(ttype)->get_elem_type());
    }
    else if (ttype->is_map()) {
      t_map* mp = static_cast<t_map*>(ttype);
      emit_maps(mp->get_key_type());
      emit_maps(mp->get_val_type());
    }
  };

  const t_program* prog = get_program();
  for (auto it = prog->get_typedefs().begin(); it != prog->get_typedefs().end(); ++it) {
    emit_maps((*it)->get_type());
  }
  for (auto it = prog->get_structs().begin(); it != prog->get_structs().end(); ++it) {
    for (auto fit = (*it)->get_members().begin(); fit != (*it)->get_members().end(); ++fit) {
      emit_maps((*fit)->get_type());
    }
  }
  for (auto it = prog->get_xceptions().begin(); it != prog->get_xceptions().end(); ++it) {
    for (auto fit = (*it)->get_members().begin(); fit != (*it)->get_members().end(); ++fit) {
      emit_maps((*fit)->get_type());
    }
  }
  for (auto it = prog->get_services().begin(); it != prog->get_services().end(); ++it) {
    for (auto sit = (*it)->get_functions().begin(); sit != (*it)->get_functions().end(); ++sit) {
      emit_maps((*sit)->get_returntype());
      if ((*sit)->get_arglist() != nullptr) {
        for (auto fit = (*sit)->get_arglist()->get_members().begin();
             fit != (*sit)->get_arglist()->get_members().end(); ++fit) {
          emit_maps((*fit)->get_type());
        }
      }
    }
  }
}

/* ------------------------------------------------------------------ */
/* Type mapping                                                        */
/* ------------------------------------------------------------------ */

string t_c_c11_generator::c_c11_type_name(t_type* ttype) {
  ttype = get_true_type(ttype);
  t_program* program = ttype->get_program();

  if (ttype->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(ttype)->get_base();
    switch (base) {
    case t_base_type::TYPE_VOID:    return "void";
    case t_base_type::TYPE_BOOL:    return "int8_t";
    case t_base_type::TYPE_I8:      return "int8_t";
    case t_base_type::TYPE_I16:     return "int16_t";
    case t_base_type::TYPE_I32:     return "int32_t";
    case t_base_type::TYPE_I64:     return "int64_t";
    case t_base_type::TYPE_DOUBLE:  return "double";
    case t_base_type::TYPE_STRING:  return "char*";
    case t_base_type::TYPE_UUID:    return "char*";
    default:                        return "void";
    }
  }

  if (ttype->is_binary()) {
    return "uint8_t*";
  }

  if (ttype->is_enum()) {
    t_enum* tenum = static_cast<t_enum*>(ttype);
    if (program != nullptr && program != program_) {
      return program->get_name() + "_" + to_snake_case(tenum->get_name()) + "_t";
    }
    return to_snake_case(tenum->get_name()) + "_t";
  }

  if (ttype->is_struct() || ttype->is_xception()) {
    t_struct* tstruct = static_cast<t_struct*>(ttype);
    if (program != nullptr && program != program_) {
      return program->get_name() + "_" + to_snake_case(tstruct->get_name()) + "_t";
    }
    return to_snake_case(tstruct->get_name()) + "_t";
  }

  if (ttype->is_list() || ttype->is_set()) {
    t_type* elem = static_cast<t_list*>(ttype)->get_elem_type();
    string elem_name = c_c11_type_name(elem);
    // Sanitize: replace * with _ for valid C identifier
    for (size_t i = 0; i < elem_name.size(); ++i) {
      if (elem_name[i] == '*') elem_name[i] = '_';
    }
    if (ttype->is_list()) {
      return "list_" + elem_name;
    }
    return "set_" + elem_name;
  }

  if (ttype->is_map()) {
    t_map* tmap = static_cast<t_map*>(ttype);
    string key_name = c_c11_type_name(tmap->get_key_type());
    string val_name = c_c11_type_name(tmap->get_val_type());
    // Sanitize: replace * with _ for valid C identifier
    for (size_t i = 0; i < key_name.size(); ++i) {
      if (key_name[i] == '*') key_name[i] = '_';
    }
    for (size_t i = 0; i < val_name.size(); ++i) {
      if (val_name[i] == '*') val_name[i] = '_';
    }
    return "map_" + key_name + "_" + val_name;
  }

  return "void";
}

// Return the actual array element type for container function arguments.
string t_c_c11_generator::c_c11_container_arg_type(t_type* ttype) {
  ttype = get_true_type(ttype);
  if (ttype->is_map()) {
    t_map* tmap = static_cast<t_map*>(ttype);
    string kn = c_c11_type_name(tmap->get_key_type());
    string vn = c_c11_type_name(tmap->get_val_type());
    for (size_t i = 0; i < kn.size(); ++i) if (kn[i] == '*') kn[i] = '_';
    for (size_t i = 0; i < vn.size(); ++i) if (vn[i] == '*') vn[i] = '_';
    return "map_" + kn + "_" + vn + "_element_t";
  }
  if (ttype->is_list() || ttype->is_set()) {
    t_type* elem = static_cast<t_list*>(ttype)->get_elem_type();
    return c_c11_type_name(elem);
  }
  return c_c11_type_name(ttype);
}

string t_c_c11_generator::c_c11_type_name_unqualified(t_type* ttype) {
  ttype = get_true_type(ttype);

  if (ttype->is_enum()) {
    return to_snake_case(static_cast<t_enum*>(ttype)->get_name()) + "_t";
  }
  if (ttype->is_struct() || ttype->is_xception()) {
    return to_snake_case(static_cast<t_struct*>(ttype)->get_name()) + "_t";
  }
  return c_c11_type_name(ttype);
}

string t_c_c11_generator::c_c11_wire_type(t_type* ttype) {
  ttype = get_true_type(ttype);

  if (ttype->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(ttype)->get_base();
    switch (base) {
    case t_base_type::TYPE_VOID:    return "T_VOID";
    case t_base_type::TYPE_BOOL:    return "T_BOOL";
    case t_base_type::TYPE_I8:      return "T_BYTE";
    case t_base_type::TYPE_I16:     return "T_I16";
    case t_base_type::TYPE_I32:     return "T_I32";
    case t_base_type::TYPE_I64:     return "T_I64";
    case t_base_type::TYPE_DOUBLE:  return "T_DOUBLE";
    case t_base_type::TYPE_STRING:  return "T_STRING";
    case t_base_type::TYPE_UUID:    return "T_UUID";
    default:                        return "T_VOID";
    }
  }

  if (ttype->is_binary()) {
    return "T_STRING";
  }

  if (ttype->is_enum()) {
    return "T_I32";
  }

  if (ttype->is_struct() || ttype->is_xception()) {
    return "T_STRUCT";
  }

  if (ttype->is_list()) {
    return "T_LIST";
  }

  if (ttype->is_set()) {
    return "T_SET";
  }

  if (ttype->is_map()) {
    return "T_MAP";
  }

  return "T_VOID";
}

string t_c_c11_generator::c_c11_wire_type_value(t_type* ttype) {
  ttype = get_true_type(ttype);

  if (ttype->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(ttype)->get_base();
    switch (base) {
    case t_base_type::TYPE_VOID:    return "0";
    case t_base_type::TYPE_BOOL:    return "2";
    case t_base_type::TYPE_I8:      return "3";
    case t_base_type::TYPE_I16:     return "6";
    case t_base_type::TYPE_I32:     return "8";
    case t_base_type::TYPE_I64:     return "10";
    case t_base_type::TYPE_DOUBLE:  return "4";
    case t_base_type::TYPE_STRING:  return "11";
    case t_base_type::TYPE_UUID:    return "16";
    default:                        return "0";
    }
  }

  if (ttype->is_binary()) {
    return "11";
  }

  if (ttype->is_enum()) {
    return "8";
  }

  if (ttype->is_struct() || ttype->is_xception()) {
    return "12";
  }

  if (ttype->is_list()) {
    return "15";
  }

  if (ttype->is_set()) {
    return "14";
  }

  if (ttype->is_map()) {
    return "13";
  }

  return "0";
}

string t_c_c11_generator::c_c11_escape_string(const string& str) {
  string result;
  for (size_t i = 0; i < str.size(); ++i) {
    char c = str[i];
    switch (c) {
    case '\\': result += "\\\\"; break;
    case '"':  result += "\\\""; break;
    case '\n': result += "\\n"; break;
    case '\r': result += "\\r"; break;
    case '\t': result += "\\t"; break;
    default:   result += c; break;
    }
  }
  return result;
}

/* ------------------------------------------------------------------ */
/* Element type for containers                                         */
/* ------------------------------------------------------------------ */

string t_c_c11_generator::c_c11_elem_type(t_type* ttype) {
  ttype = get_true_type(ttype);

  if (ttype->is_list() || ttype->is_set()) {
    t_type* elem = static_cast<t_list*>(ttype)->get_elem_type();
    string name = c_c11_type_name(elem);
    if (elem->is_struct() || elem->is_xception()) {
      return name + "*";
    }
    return name;
  }
  if (ttype->is_map()) {
    t_map* mp = static_cast<t_map*>(ttype);
    string kn = c_c11_type_name(mp->get_key_type());
    string vn = c_c11_type_name(mp->get_val_type());
    string safe_kn = kn, safe_vn = vn;
    for (size_t i = 0; i < safe_kn.size(); ++i) if (safe_kn[i] == '*') safe_kn[i] = '_';
    for (size_t i = 0; i < safe_vn.size(); ++i) if (safe_vn[i] == '*') safe_vn[i] = '_';
    return "map_" + safe_kn + "_" + safe_vn + "_element_t";
  }
  return "void";
}

string t_c_c11_generator::c_c11_map_elem_struct(t_map* tmap) {
  string kn = c_c11_type_name(tmap->get_key_type());
  string vn = c_c11_type_name(tmap->get_val_type());
  string safe_kn = kn, safe_vn = vn;
  for (size_t i = 0; i < safe_kn.size(); ++i) if (safe_kn[i] == '*') safe_kn[i] = '_';
  for (size_t i = 0; i < safe_vn.size(); ++i) if (safe_vn[i] == '*') safe_vn[i] = '_';
  return "map_" + safe_kn + "_" + safe_vn + "_element_t";
}

string t_c_c11_generator::c_c11_const_value(t_type* ttype, t_const_value* value) {
  if (value == nullptr) {
    return "0";
  }

  ttype = get_true_type(ttype);

  if (ttype->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(ttype)->get_base();
    switch (base) {
    case t_base_type::TYPE_BOOL:
      return value->get_integer() != 0 ? "1" : "0";
    case t_base_type::TYPE_I8:
      return std::to_string(value->get_integer());
    case t_base_type::TYPE_I16:
      return std::to_string(value->get_integer());
    case t_base_type::TYPE_I32:
      return std::to_string(value->get_integer());
    case t_base_type::TYPE_I64: {
      int64_t ival = value->get_integer();
      return std::to_string(ival) + "LL";
    }
    case t_base_type::TYPE_DOUBLE: {
      stringstream ss;
      ss << value->get_double();
      return ss.str();
    }
    case t_base_type::TYPE_STRING:
      return "\"" + c_c11_escape_string(value->get_string()) + "\"";
    case t_base_type::TYPE_UUID:
      return "\"" + c_c11_escape_string(value->get_uuid()) + "\"";
    case t_base_type::TYPE_VOID:
      return "0";
    default:
      return "0";
    }
  }

  if (ttype->is_binary()) {
    return "\"" + c_c11_escape_string(value->get_string()) + "\"";
  }

  if (ttype->is_enum()) {
    return value->get_identifier();
  }

  if (ttype->is_uuid()) {
    return "\"" + c_c11_escape_string(value->get_uuid()) + "\"";
  }

  return "0";
}

/* ------------------------------------------------------------------ */
/* Struct type name helpers                                            */
/* ------------------------------------------------------------------ */

string t_c_c11_generator::get_struct_type_name(t_struct* tstruct) {
  t_program* program = tstruct->get_program();
  if (program != nullptr && program != program_) {
    return program->get_name() + "_" + to_snake_case(tstruct->get_name()) + "_t";
  }
  return to_snake_case(tstruct->get_name()) + "_t";
}

string t_c_c11_generator::get_enum_type_name(t_enum* tenum) {
  t_program* program = tenum->get_program();
  if (program != nullptr && program != program_) {
    return program->get_name() + "_" + to_snake_case(tenum->get_name()) + "_t";
  }
  return to_snake_case(tenum->get_name()) + "_t";
}

/* ------------------------------------------------------------------ */
/* init_generator / close_generator                                    */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::init_generator() {
  string program_name = get_program()->get_name();
  string header_name = get_out_dir() + program_name + ".h";
  string source_name = get_out_dir() + program_name + ".c";

  f_header_.open(header_name.c_str());
  f_source_.open(source_name.c_str());

  /* Write file headers */
  f_header_ << "/*" << '\n';
  f_header_ << " * Autogenerated by Thrift Compiler (" << THRIFT_VERSION << ")" << '\n';
  f_header_ << " *" << '\n';
  f_header_ << " * DO NOT EDIT UNLESS YOU ARE SURE THAT YOU KNOW WHAT YOU ARE DOING" << '\n';
  f_header_ << " */" << '\n';
  f_header_ << '\n';

  f_source_ << "/*" << '\n';
  f_source_ << " * Autogenerated by Thrift Compiler (" << THRIFT_VERSION << ")" << '\n';
  f_source_ << " *" << '\n';
  f_source_ << " * DO NOT EDIT UNLESS YOU ARE SURE THAT YOU KNOW WHAT YOU ARE DOING" << '\n';
  f_source_ << " */" << '\n';

  /* Source file includes — strict order per coding.md */
  f_source_ << "#define _POSIX_C_SOURCE 200809L" << '\n';
  f_source_ << "#include \"" << program_name << ".h\"" << '\n';
  f_source_ << "#include \"thrift/c_c11/thrift.h\"" << '\n';
  f_source_ << "#include \"thrift/c_c11/protocol/thrift_protocol.h\"" << '\n';
  f_source_ << "#include \"thrift/c_c11/transport/thrift_transport.h\"" << '\n';
  f_source_ << '\n';
  f_source_ << "#include <stdint.h>" << '\n';
  f_source_ << "#include <stdlib.h>" << '\n';
  f_source_ << "#include <stddef.h>" << '\n';
  f_source_ << "#include <string.h>" << '\n';
  f_source_ << '\n';

  /* Collect cross-program includes from all types */
  collect_all_includes();

  /* Emit cross-program includes (after coding.md strict include order) */
  for (const auto& inc : includes_) {
    f_source_ << "#include \"" << inc << "\"" << '\n';
  }
  if (!includes_.empty()) {
    f_source_ << '\n';
  }

  string guard = "THRIFT_C_C11_" + to_upper(program_name) + "_H";
  f_header_ << "#ifndef " << guard << '\n';
  f_header_ << "#define " << guard << '\n';

  /* Header includes — strict order per coding.md */
  f_header_ << "#include <stdint.h>" << '\n';
  f_header_ << "#include \"thrift/c_c11/thrift.h\"" << '\n';
  f_header_ << "#include \"thrift/c_c11/protocol/thrift_protocol_binary.h\"" << '\n';

  /* Enum typedefs must come before anything that uses them */
  emit_enums(f_header_);

  /* Container typedefs */
  emit_container_typedefs(f_header_);

  /* Struct forward declarations for map element struct pointers */
  emit_struct_fwd_decls(f_header_);

  /* Map element structs must come before struct definitions (structs reference them) */
  emit_all_map_elem_structs(f_header_);

  /* Struct definitions */
  const t_program* prog = get_program();
  for (auto it = prog->get_structs().begin(); it != prog->get_structs().end(); ++it) {
    render_struct_definition(f_header_, *it);
  }
  for (auto it = prog->get_xceptions().begin(); it != prog->get_xceptions().end(); ++it) {
    render_struct_definition(f_header_, *it);
  }

  f_header_ << '\n';
}

void t_c_c11_generator::close_generator() {
  string program_name = get_program()->get_name();
  string guard = "THRIFT_C_C11_" + to_upper(program_name) + "_H";

  /* Header: emit cross-program includes */
  f_header_ << '\n';
  for (const auto& inc : includes_) {
    f_header_ << "#include \"" << inc << "\"" << '\n';
  }
  if (!includes_.empty()) {
    f_header_ << '\n';
  }

  f_header_ << "#endif /* " << guard << " */" << '\n';

  f_header_.close();
  f_source_.close();
}

/* ------------------------------------------------------------------ */
/* display_name                                                        */
/* ------------------------------------------------------------------ */

string t_c_c11_generator::display_name() const {
  return "C99/C11";
}

/* ------------------------------------------------------------------ */
/* generate_typedef                                                    */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::generate_typedef(t_typedef* ttypedef) {
  t_type* base = ttypedef->get_type();
  string type_name = to_snake_case(ttypedef->get_name()) + "_t";
  string underlying = c_c11_type_name(get_true_type(base));

  f_header_ << "typedef " << underlying << " " << type_name << ";" << '\n';
  f_header_ << '\n';

  (void)underlying;
}

/* ------------------------------------------------------------------ */
/* generate_enum                                                       */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::generate_enum(t_enum* tenum) {
  // Enum is now emitted in init_generator via emit_enums.
  (void)tenum;
}

void t_c_c11_generator::render_enum_definition(ostream& out, t_enum* tenum) {
  string type_name = get_enum_type_name(tenum);
  string guard = "THRIFT_C_C11_ENUM_" + to_upper(tenum->get_name()) + "_H";

  out << "/* Enum: " << tenum->get_name() << " */" << '\n';
  out << "#ifndef " << guard << '\n';
  out << "#define " << guard << '\n';
  out << '\n';

  out << "typedef enum " << type_name << " {" << '\n';

  vector<t_enum_value*> constants = tenum->get_constants();
  for (size_t i = 0; i < constants.size(); ++i) {
    t_enum_value* ev = constants[i];
    out << "    " << ev->get_name() << " = " << ev->get_value() << ",";
    if (i < constants.size() - 1) {
      out << '\n';
    }
  }
  out << '\n';
  out << "} " << type_name << ";" << '\n';
  out << '\n';
  out << "#endif /* " << guard << " */" << '\n';
  out << '\n';

  (void)type_name;
}

void t_c_c11_generator::render_enum_wire_value(ostream& out, t_enum* tenum) {
  string func_name = to_snake_case(tenum->get_name()) + "_wire_type";

  f_source_ << "/* Wire type helper for enum: " << tenum->get_name() << " */" << '\n';
  f_source_ << "static int " << func_name << "(int32_t value) {" << '\n';
  f_source_ << "    (void)value;" << '\n';
  f_source_ << "    return 8;  /* T_I32 */" << '\n';
  f_source_ << "}" << '\n';
  f_source_ << '\n';
}

/* ------------------------------------------------------------------ */
/* generate_const                                                      */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::generate_const(t_const* tconst) {
  string name = to_snake_case(tconst->get_name());
  t_type* type = tconst->get_type();
  t_const_value* value = tconst->get_value();

  if (value == nullptr) {
    return;
  }

  type = get_true_type(type);

  if (type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(type)->get_base();

    if (base == t_base_type::TYPE_VOID) {
      return;
    }

    if (base == t_base_type::TYPE_STRING || base == t_base_type::TYPE_UUID) {
      f_header_ << "extern const char* " << name << ";" << '\n';
      f_source_ << "const char* " << name << " = \""
                << c_c11_escape_string(value->get_string()) << "\";" << '\n';
      f_source_ << '\n';
    }
    else if (base == t_base_type::TYPE_BOOL) {
      f_source_ << "static const int8_t " << name << " = "
                << (value->get_integer() != 0 ? "1" : "0") << ";" << '\n';
      f_source_ << '\n';
    }
    else if (base == t_base_type::TYPE_I8 || base == t_base_type::TYPE_I16 ||
             base == t_base_type::TYPE_I32) {
      f_header_ << "extern const int32_t " << name << ";" << '\n';
      f_source_ << "const int32_t " << name << " = "
                << value->get_integer() << ";" << '\n';
      f_source_ << '\n';
    }
    else if (base == t_base_type::TYPE_I64) {
      f_header_ << "extern const int64_t " << name << ";" << '\n';
      f_source_ << "const int64_t " << name << " = "
                << value->get_integer() << "LL;" << '\n';
      f_source_ << '\n';
    }
    else if (base == t_base_type::TYPE_DOUBLE) {
      stringstream ss;
      ss << value->get_double();
      f_source_ << "static const double " << name << " = " << ss.str() << ";" << '\n';
      f_source_ << '\n';
    }
  }
  else if (type->is_enum()) {
    f_header_ << "extern const int32_t " << name << ";" << '\n';
    f_source_ << "const int32_t " << name << " = " << value->get_integer() << ";" << '\n';
    f_source_ << '\n';
  }
}

/* ------------------------------------------------------------------ */
/* generate_struct                                                     */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::generate_struct(t_struct* tstruct) {
  // Struct definition is now emitted in init_generator.
  render_struct_alloc(f_source_, tstruct, get_struct_type_name(tstruct));
  render_struct_free(f_source_, tstruct, get_struct_type_name(tstruct));
  render_struct_reader(f_source_, tstruct,
                       to_snake_case(tstruct->get_name()) + "_read",
                       false);
  render_struct_writer(f_source_, tstruct,
                       to_snake_case(tstruct->get_name()) + "_write");
}

void t_c_c11_generator::generate_xception(t_struct* txception) {
  // Xception definition is now emitted in init_generator.
  render_struct_alloc(f_source_, txception, get_struct_type_name(txception));
  render_struct_free(f_source_, txception, get_struct_type_name(txception));
  render_struct_reader(f_source_, txception,
                       to_snake_case(txception->get_name()) + "_read",
                       true);
  render_struct_writer(f_source_, txception,
                       to_snake_case(txception->get_name()) + "_write");
}

void t_c_c11_generator::render_struct_definition(ostream& out, t_struct* tstruct) {
  string type_name = get_struct_type_name(tstruct);
  string snake_name = to_snake_case(tstruct->get_name());
  vector<t_field*> members = tstruct->get_members();
  string guard = "THRIFT_C_C11_STRUCT_" + to_upper(snake_name) + "_H";

  out << "/* Struct: " << tstruct->get_name() << " */" << '\n';
  out << "#ifndef " << guard << '\n';
  out << "#define " << guard << '\n';
  out << '\n';

  /* Struct definition */
  out << "typedef struct " << type_name << " {" << '\n';

  /* __isset field */
  out << "    int32_t __isset;" << '\n';

  for (size_t i = 0; i < members.size(); ++i) {
    t_field* member = members[i];
    t_type* real_type = get_true_type(member->get_type());
    string field_name = to_snake_case(member->get_name());

    /* Struct fields are pointers */
    if (real_type->is_struct() || real_type->is_xception()) {
      string type_name = c_c11_type_name(real_type);
      out << "    " << type_name << "* " << field_name << ";" << '\n';
    }
    /* Container fields: use raw pointer + size field */
    else if (real_type->is_list() || real_type->is_set() || real_type->is_map()) {
      string elem_type = c_c11_elem_type(real_type);
      out << "    " << elem_type << "* " << field_name << ";" << '\n';
      out << "    int32_t " << field_name << "_size;" << '\n';
    }
    /* String fields: char* */
    else if (real_type->is_string()) {
      out << "    char* " << field_name << ";" << '\n';
    }
    /* UUID fields: char* for simplicity (can't assign to arrays) */
    else if (real_type->is_uuid()) {
      out << "    char* " << field_name << ";" << '\n';
    }
    else {
      string field_type = c_c11_type_name(real_type);
      out << "    " << field_type << " " << field_name << ";" << '\n';
    }
  }

  out << '\n';
  out << "} " << type_name << ";" << '\n';
  out << '\n';

  /* Extern function declarations — typed for type safety */
  out << "extern " << type_name << "* " << snake_name << "_alloc(void);" << '\n';
  out << "extern void " << snake_name << "_free(" << type_name << "* self);" << '\n';
  out << "extern int " << snake_name << "_read(" << type_name << "* self, thrift_protocol_t *proto);" << '\n';
  out << "extern int " << snake_name << "_write(const " << type_name << "* self, thrift_protocol_t *proto);" << '\n';
  out << '\n';
  out << "#endif /* " << guard << " */" << '\n';
  out << '\n';
}

/* ------------------------------------------------------------------ */
/* Struct alloc                                                        */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_struct_alloc(ostream& out, t_struct* tstruct,
                                             const string& type_name) {
  string snake_name = to_snake_case(tstruct->get_name());

  out << "/* alloc: " << type_name << " */" << '\n';
  out << type_name << "* " << snake_name << "_alloc(void) {" << '\n';
  out << "    " << type_name << "* self = calloc(1, sizeof(*self));" << '\n';
  out << "    return self;" << '\n';
  out << "}" << '\n';
  out << '\n';
}

/* ------------------------------------------------------------------ */
/* Struct free                                                         */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_struct_free(ostream& out, t_struct* tstruct,
                                           const string& type_name) {
  string snake_name = to_snake_case(tstruct->get_name());
  vector<t_field*> members = tstruct->get_members();

  out << "/* free: " << type_name << " */" << '\n';
  out << "static void " << snake_name << "_free_impl(" << type_name << "* self) {" << '\n';
  out << "    if (self == NULL) return;" << '\n';
  out << '\n';

  for (size_t i = 0; i < members.size(); ++i) {
    t_field* member = members[i];
    string field_name = to_snake_case(member->get_name());
    t_type* real_type = get_true_type(member->get_type());

    if (real_type->is_string() && !real_type->is_binary()) {
      out << "    free(self->" << field_name << ");" << '\n';
      out << "    self->" << field_name << " = NULL;" << '\n';
    }
    else if (real_type->is_binary()) {
      out << "    free(self->" << field_name << ");" << '\n';
      out << "    self->" << field_name << " = NULL;" << '\n';
    }
    else if (real_type->is_struct() || real_type->is_xception()) {
      string struct_name = c_c11_type_name_unqualified(real_type);
      string func_name = struct_name;
      if (func_name.size() >= 2 && func_name.substr(func_name.size() - 2) == "_t") {
        func_name = func_name.substr(0, func_name.size() - 2);
      }
      out << "    if (self->" << field_name << " != NULL) { " << func_name << "_free(self->" << field_name << "); }" << '\n';
      out << "    self->" << field_name << " = NULL;" << '\n';
    }
    else if (real_type->is_list() || real_type->is_set()) {
      t_type* elem = static_cast<t_list*>(real_type)->get_elem_type();
      t_type* et = get_true_type(elem);
      if (et->is_string() || et->is_uuid()) {
        out << "    for (int32_t i = 0; i < self->" << field_name << "_size; ++i) free(self->" << field_name << "[i]);" << '\n';
      }
      else if (et->is_struct() || et->is_xception()) {
        string struct_name = c_c11_type_name_unqualified(et);
        string func_name = struct_name;
        if (func_name.size() >= 2 && func_name.substr(func_name.size() - 2) == "_t") {
          func_name = func_name.substr(0, func_name.size() - 2);
        }
        out << "    for (int32_t i = 0; i < self->" << field_name << "_size; ++i) " << func_name << "_free(self->" << field_name << "[i]);" << '\n';
      }
      out << "    free(self->" << field_name << ");" << '\n';
      out << "    self->" << field_name << " = NULL;" << '\n';
      out << "    self->" << field_name << "_size = 0;" << '\n';
    }
    else if (real_type->is_map()) {
      t_map* mp = static_cast<t_map*>(real_type);
      t_type* kt = get_true_type(mp->get_key_type());
      t_type* vt = get_true_type(mp->get_val_type());
      if (kt->is_string() || kt->is_uuid()) {
        out << "    for (int32_t i = 0; i < self->" << field_name << "_size; ++i) free(self->" << field_name << "[i].key);" << '\n';
      }
      if (vt->is_string() || vt->is_uuid()) {
        out << "    for (int32_t i = 0; i < self->" << field_name << "_size; ++i) free(self->" << field_name << "[i].value);" << '\n';
      }
      else if (vt->is_struct() || vt->is_xception()) {
        string struct_name = c_c11_type_name_unqualified(vt);
        string func_name = struct_name;
        if (func_name.size() >= 2 && func_name.substr(func_name.size() - 2) == "_t") {
          func_name = func_name.substr(0, func_name.size() - 2);
        }
        out << "    for (int32_t i = 0; i < self->" << field_name << "_size; ++i) " << func_name << "_free(self->" << field_name << "[i].value);" << '\n';
      }
      out << "    free(self->" << field_name << ");" << '\n';
      out << "    self->" << field_name << " = NULL;" << '\n';
      out << "    self->" << field_name << "_size = 0;" << '\n';
    }
  }

  out << "    free(self);" << '\n';
  out << "}" << '\n';
  out << '\n';

  /* Public free */
  out << "void " << snake_name << "_free(" << type_name << "* self) {" << '\n';
  out << "    " << snake_name << "_free_impl(self);" << '\n';
  out << "}" << '\n';
  out << '\n';
}

/* ------------------------------------------------------------------ */
/* Struct reader                                                       */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_struct_reader(ostream& out, t_struct* tstruct,
                                             const string& func_name,
                                             bool is_exception) {
  string snake_name = to_snake_case(tstruct->get_name());
  vector<t_field*> members = tstruct->get_members();

  out << "/* read: " << func_name << " */" << '\n';
  out << "int " << func_name << "(" << get_struct_type_name(tstruct) << "* self, thrift_protocol_t *proto) {" << '\n';
  out << "    if (self == NULL || proto == NULL) return -1;" << '\n';
  out << '\n';

  /* struct begin */
  out << "    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;" << '\n';
  out << '\n';

  /* field loop */
  out << "    {" << '\n';
  out << "        const char *field_name = NULL;" << '\n';
  out << "        t_type_t field_type = T_STOP;" << '\n';
  out << "        int16_t field_id = 0;" << '\n';
  out << '\n';
  out << "        while (1) {" << '\n';
  out << "            int bytes = thrift_protocol_read_field_begin(proto, &field_name, &field_type, &field_id);" << '\n';
  out << "            if (bytes < 0) return -1;" << '\n';
  out << "            if (field_type == T_STOP) break;" << '\n';
  out << '\n';
  out << "            switch (field_id) {" << '\n';

  for (size_t i = 0; i < members.size(); ++i) {
    t_field* member = members[i];
    int fid = static_cast<int>(member->get_key());
    string field_name = to_snake_case(member->get_name());
    string target = "self->" + field_name;

    out << "            case " << fid << ": /* " << field_name << " */" << '\n';
    render_field_reader(out, member, target, is_exception);
    out << "                if (thrift_protocol_read_field_end(proto) < 0) return -1;" << '\n';
    out << "                break;" << '\n';
    out << '\n';
  }

  out << "            default:" << '\n';
  out << "                /* skip unknown field */" << '\n';
  out << "                if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
  out << "                if (thrift_protocol_read_field_end(proto) < 0) return -1;" << '\n';
  out << "                break;" << '\n';
  out << "            }" << '\n';
  out << "        }" << '\n';
  out << "    }" << '\n';
  out << '\n';

  /* struct end */
  out << "    return thrift_protocol_read_struct_end(proto) < 0 ? -1 : 0;" << '\n';
  out << "}" << '\n';
  out << '\n';
}

/* ------------------------------------------------------------------ */
/* Struct writer                                                       */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_struct_writer(ostream& out, t_struct* tstruct,
                                             const string& func_name) {
  vector<t_field*> members = tstruct->get_members();
  string snake_name = to_snake_case(tstruct->get_name());

  out << "/* write: " << func_name << " */" << '\n';
  out << "int " << func_name << "(const " << get_struct_type_name(tstruct) << "* self, thrift_protocol_t *proto) {" << '\n';
  out << "    if (self == NULL || proto == NULL) return -1;" << '\n';
  out << '\n';

  /* struct begin */
  out << "    if (thrift_protocol_write_struct_begin(proto, \"" << snake_name << "\") < 0) return -1;" << '\n';
  out << '\n';

  for (size_t i = 0; i < members.size(); ++i) {
    t_field* member = members[i];
    int fid = static_cast<int>(member->get_key());
    string field_name = to_snake_case(member->get_name());
    string source = "self->" + field_name;

    render_field_writer(out, member, source, false);
    out << "    if (thrift_protocol_write_field_end(proto) < 0) return -1;" << '\n';
    out << '\n';
  }

  /* field stop */
  out << "    if (thrift_protocol_write_field_stop(proto) < 0) return -1;" << '\n';
  out << '\n';

  /* struct end */
  out << "    return thrift_protocol_write_struct_end(proto) < 0 ? -1 : 0;" << '\n';
  out << "}" << '\n';
  out << '\n';
}

/* ------------------------------------------------------------------ */
/* Field reader                                                        */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_field_reader(ostream& out, t_field* tfield,
                                            const string& target,
                                            bool is_exception) {
  t_type* real_type = get_true_type(tfield->get_type());
  string wire_type = c_c11_wire_type_value(real_type);
  string field_name = to_snake_case(tfield->get_name());

  (void)is_exception;
  (void)field_name;

  if (real_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(real_type)->get_base();

    if (base == t_base_type::TYPE_I8) {
      out << "                if (field_type == T_BYTE) {" << '\n';
      out << "                    int8_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_byte(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
      out << "                }" << '\n';
      out << "                else {" << '\n';
      out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
    }
    else if (base == t_base_type::TYPE_BOOL) {
      out << "                if (field_type == T_BOOL) {" << '\n';
      out << "                    int8_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_bool(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
      out << "                }" << '\n';
      out << "                else {" << '\n';
      out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
    }
    else if (base == t_base_type::TYPE_I16) {
      out << "                if (field_type == T_I16) {" << '\n';
      out << "                    int16_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_i16(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
      out << "                }" << '\n';
      out << "                else {" << '\n';
      out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
    }
    else if (base == t_base_type::TYPE_I32) {
      out << "                if (field_type == T_I32) {" << '\n';
      out << "                    int32_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_i32(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
      out << "                }" << '\n';
      out << "                else {" << '\n';
      out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
    }
    else if (base == t_base_type::TYPE_I64) {
      out << "                if (field_type == T_I64) {" << '\n';
      out << "                    int64_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_i64(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
      out << "                }" << '\n';
      out << "                else {" << '\n';
      out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
    }
    else if (base == t_base_type::TYPE_DOUBLE) {
      out << "                if (field_type == T_DOUBLE) {" << '\n';
      out << "                    double tmp = 0.0;" << '\n';
      out << "                    if (thrift_protocol_read_double(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
      out << "                }" << '\n';
      out << "                else {" << '\n';
      out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
    }
    else if (base == t_base_type::TYPE_STRING || base == t_base_type::TYPE_UUID) {
      /* String: read into temp, strdup to target */
      out << "                if (field_type == T_STRING) {" << '\n';
      out << "                    const char *tmp = NULL;" << '\n';
      out << "                    if (thrift_protocol_read_string(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    if (tmp != NULL) {" << '\n';
      out << "                        free(" << target << ");" << '\n';
      out << "                        " << target << " = strdup(tmp);" << '\n';
      out << "                    }" << '\n';
      out << "                }" << '\n';
      out << "                else {" << '\n';
      out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
    }
    else {
      out << "                /* TODO: read " << t_base_type::t_base_name(base) << " */" << '\n';
      out << "                if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    }
  }
  else if (real_type->is_enum()) {
    out << "                if (field_type == T_I32) {" << '\n';
    out << "                    int32_t tmp = 0;" << '\n';
    out << "                    if (thrift_protocol_read_i32(proto, &tmp) < 0) return -1;" << '\n';
    out << "                    " << target << " = tmp;" << '\n';
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else if (real_type->is_struct() || real_type->is_xception()) {
    string struct_name = c_c11_type_name_unqualified(real_type);
    // Strip trailing _t from type name for function names
    string func_name = struct_name;
    if (func_name.size() >= 2 && func_name.substr(func_name.size() - 2) == "_t") {
      func_name = func_name.substr(0, func_name.size() - 2);
    }
    string full_struct_name = get_struct_type_name(static_cast<t_struct*>(real_type));
    out << "                if (field_type == T_STRUCT) {" << '\n';
    out << "                    " << full_struct_name << "* tmp = " << func_name << "_alloc();" << '\n';
    out << "                    if (tmp == NULL) return -1;" << '\n';
    out << "                    if (" << func_name << "_read(tmp, proto) < 0) {" << '\n';
    out << "                        " << func_name << "_free(tmp);" << '\n';
    out << "                        return -1;" << '\n';
    out << "                    }" << '\n';
    out << "                    " << target << " = tmp;" << '\n';
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else if (real_type->is_list()) {
    t_type* elem = static_cast<t_list*>(real_type)->get_elem_type();
    out << "                if (field_type == T_LIST) {" << '\n';
    out << "                    t_type_t list_et = T_STOP;" << '\n';
    out << "                    size_t list_len = 0;" << '\n';
    out << "                    if (thrift_protocol_read_list_begin(proto, &list_et, &list_len) < 0) return -1;" << '\n';
    out << "                    " << c_c11_elem_type(real_type) << "* tmp = list_len > 0 ? calloc(list_len, sizeof(*" << target << ")) : NULL;" << '\n';
    out << "                    " << target << "_size = (int32_t)list_len;" << '\n';
    out << "                    for (int32_t i = 0; i < (int32_t)list_len; ++i) {" << '\n';
    render_container_element_reader(out, elem, target, "proto", 6);
    out << "                    }" << '\n';
    out << "                    if (thrift_protocol_read_list_end(proto) < 0) {" << '\n';
    out << "                        free(tmp);" << '\n';
    out << "                        return -1;" << '\n';
    out << "                    }" << '\n';
    out << "                    " << target << " = tmp;" << '\n';
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else if (real_type->is_set()) {
    t_type* elem = static_cast<t_set*>(real_type)->get_elem_type();
    out << "                if (field_type == T_SET) {" << '\n';
    out << "                    t_type_t set_et = T_STOP;" << '\n';
    out << "                    size_t set_len = 0;" << '\n';
    out << "                    if (thrift_protocol_read_set_begin(proto, &set_et, &set_len) < 0) return -1;" << '\n';
    out << "                    " << c_c11_elem_type(real_type) << "* tmp = set_len > 0 ? calloc(set_len, sizeof(*" << target << ")) : NULL;" << '\n';
    out << "                    " << target << "_size = (int32_t)set_len;" << '\n';
    out << "                    for (int32_t i = 0; i < (int32_t)set_len; ++i) {" << '\n';
    render_container_element_reader(out, elem, target, "proto", 6);
    out << "                    }" << '\n';
    out << "                    if (thrift_protocol_read_set_end(proto) < 0) {" << '\n';
    out << "                        free(tmp);" << '\n';
    out << "                        return -1;" << '\n';
    out << "                    }" << '\n';
    out << "                    " << target << " = tmp;" << '\n';
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else if (real_type->is_map()) {
    render_map_element_reader(out, static_cast<t_map*>(real_type), target, "proto");
  }
  else {
    out << "                /* TODO: skip " << real_type->get_name() << " */" << '\n';
    out << "                if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
  }
}

/* ------------------------------------------------------------------ */
/* Field writer                                                        */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_field_writer(ostream& out, t_field* tfield,
                                            const string& source,
                                            bool is_exception) {
  t_type* real_type = get_true_type(tfield->get_type());
  string wire_type = c_c11_wire_type(real_type);
  string field_name = to_snake_case(tfield->get_name());
  int fid = static_cast<int>(tfield->get_key());

  (void)is_exception;
  (void)field_name;

  out << "    if (thrift_protocol_write_field_begin(proto, \"" << field_name << "\", "
      << wire_type << ", " << fid << ") < 0) return -1;" << '\n';

  if (real_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(real_type)->get_base();
    string write_func;

    switch (base) {
    case t_base_type::TYPE_I8:
      out << "    if (thrift_protocol_write_byte(proto, " << source << ") < 0) return -1;" << '\n';
      return;
    case t_base_type::TYPE_BOOL:
      out << "    if (thrift_protocol_write_bool(proto, " << source << ") < 0) return -1;" << '\n';
      return;
    case t_base_type::TYPE_I16:
      out << "    if (thrift_protocol_write_i16(proto, " << source << ") < 0) return -1;" << '\n';
      return;
    case t_base_type::TYPE_I32:
      out << "    if (thrift_protocol_write_i32(proto, " << source << ") < 0) return -1;" << '\n';
      return;
    case t_base_type::TYPE_I64:
      out << "    if (thrift_protocol_write_i64(proto, " << source << ") < 0) return -1;" << '\n';
      return;
    case t_base_type::TYPE_DOUBLE:
      out << "    if (thrift_protocol_write_double(proto, " << source << ") < 0) return -1;" << '\n';
      return;
    case t_base_type::TYPE_STRING:
    case t_base_type::TYPE_UUID:
      out << "    if (thrift_protocol_write_string(proto, " << source << ") < 0) return -1;" << '\n';
      return;
    default:
      out << "    /* TODO: write " << t_base_type::t_base_name(base) << " */" << '\n';
      return;
    }
  }
  else if (real_type->is_enum()) {
    out << "    if (thrift_protocol_write_i32(proto, " << source << ") < 0) return -1;" << '\n';
  }
  else if (real_type->is_struct() || real_type->is_xception()) {
    string func_name = to_snake_case(real_type->get_name()) + "_write";
    out << "    if (" << func_name << "(" << source << ", proto) < 0) return -1;" << '\n';
  }
  else if (real_type->is_list()) {
    t_type* elem = static_cast<t_list*>(real_type)->get_elem_type();
    string elem_type_name = c_c11_elem_type(real_type);
    out << "    if (self->" << field_name << "_size < 0) {" << '\n';
    out << "        if (thrift_protocol_write_list_begin(proto, " << c_c11_wire_type(elem) << ", 0) < 0) return -1;" << '\n';
    out << "    } else {" << '\n';
    out << "        if (thrift_protocol_write_list_begin(proto, " << c_c11_wire_type(elem) << ", (size_t)self->" << field_name << "_size) < 0) return -1;" << '\n';
    out << "    }" << '\n';
    out << "    if (self->" << field_name << "_size > 0) {" << '\n';
    out << "        for (int32_t i = 0; i < self->" << field_name << "_size; ++i) {" << '\n';
    render_container_element_writer(out, elem, "self->" + field_name, "proto", 10);
    out << "        }" << '\n';
    out << "    }" << '\n';
    out << "    if (thrift_protocol_write_list_end(proto) < 0) return -1;" << '\n';
  }
  else if (real_type->is_set()) {
    t_type* elem = static_cast<t_set*>(real_type)->get_elem_type();
    out << "    if (self->" << field_name << "_size < 0) {" << '\n';
    out << "        if (thrift_protocol_write_set_begin(proto, " << c_c11_wire_type(elem) << ", 0) < 0) return -1;" << '\n';
    out << "    } else {" << '\n';
    out << "        if (thrift_protocol_write_set_begin(proto, " << c_c11_wire_type(elem) << ", (size_t)self->" << field_name << "_size) < 0) return -1;" << '\n';
    out << "    }" << '\n';
    out << "    if (self->" << field_name << "_size > 0) {" << '\n';
    out << "        for (int32_t i = 0; i < self->" << field_name << "_size; ++i) {" << '\n';
    render_container_element_writer(out, elem, "self->" + field_name, "proto", 10);
    out << "        }" << '\n';
    out << "    }" << '\n';
    out << "    if (thrift_protocol_write_set_end(proto) < 0) return -1;" << '\n';
  }
  else if (real_type->is_map()) {
    render_map_element_writer(out, static_cast<t_map*>(real_type), "self->" + field_name, "proto");
  }
  else {
    out << "    /* TODO: write " << real_type->get_name() << " */" << '\n';
  }
}

/* ------------------------------------------------------------------ */
/* generate_service                                                    */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::generate_service(t_service* tservice) {
  render_service_method_args_struct(f_header_, tservice);
  render_service_method_result_struct(f_header_, tservice);
  render_service_method_args_impl(f_source_, tservice);
  render_service_method_result_impl(f_source_, tservice);
  render_service_client(f_header_, tservice);
  render_service_server(f_header_, tservice);
  render_service_client(f_source_, tservice);
  render_service_server(f_source_, tservice);
  render_service_process_function(f_source_, tservice);
}

void t_c_c11_generator::render_service_client(ostream& out, t_service* tservice) {
  string service_name = to_snake_case(tservice->get_name());
  string client_name = service_name + "_client_t";
  vector<t_function*> functions = tservice->get_functions();

  if (&out == &f_header_) {
    /* Header: declare client struct */
    out << "/* Service: " << tservice->get_name() << " — client */" << '\n';
    out << "typedef struct " << client_name << " {" << '\n';
    out << "    thrift_transport_t *transport;" << '\n';
    out << "    thrift_protocol_t *protocol;" << '\n';

    for (size_t i = 0; i < functions.size(); ++i) {
      t_function* func = functions[i];
      string method_name = service_name + "_" + to_snake_case(func->get_name());
      t_type* ret_type = get_true_type(func->get_returntype());

      out << "    int (*" << method_name << ")(";
      if (func->get_arglist() != nullptr) {
        vector<t_field*> args = func->get_arglist()->get_members();
        for (size_t j = 0; j < args.size(); ++j) {
          if (j > 0) out << ", ";
          t_type* arg_true = get_true_type(args[j]->get_type());
          string atype;
          if (arg_true->is_list() || arg_true->is_set() || arg_true->is_map()) {
            atype = c_c11_container_arg_type(arg_true);
            out << "const " << atype << " *arg_" << to_snake_case(args[j]->get_name());
            out << ", int32_t arg_" << to_snake_case(args[j]->get_name()) << "_size";
          } else {
            atype = c_c11_type_name(arg_true);
            // Strings/UUIDs already have pointer in type name, don't add extra *
            if (atype.find('*') != string::npos || atype.find('[') != string::npos) {
              out << "const " << atype << " arg_" << to_snake_case(args[j]->get_name());
            }
            else {
              out << "const " << atype << " *arg_" << to_snake_case(args[j]->get_name());
            }
          }
        }
      }
      // Non-void return type gets an output parameter
      if (!ret_type->is_base_type() ||
          static_cast<t_base_type*>(ret_type)->get_base() != t_base_type::TYPE_VOID) {
        if (func->get_arglist() != nullptr && !func->get_arglist()->get_members().empty()) {
          out << ", ";
        }
        string rn = c_c11_type_name(ret_type);
        // For string/uuid (char*), use * result → char** result → *result = strdup()
        // For primitives (int8_t etc), use * result → int8_t* → *result = tmp
        // For structs, use ** result → struct_t** → *result = tmp (where tmp is struct_t*)
        if (rn.find('*') != string::npos) {
          // char* → char** result
          out << rn << "* result";
        } else if (ret_type->is_struct() || ret_type->is_xception()) {
          // struct_t → struct_t** result
          out << rn << "** result";
        } else {
          // int8_t → int8_t* result
          out << rn << "* result";
        }
      }
      out << ");" << '\n';
    }

    out << "} " << client_name << ";" << '\n';
    out << '\n';

    out << "extern " << client_name << "* " << service_name << "_client_new(thrift_transport_t *transport);" << '\n';
    out << "extern void " << service_name << "_client_free(" << client_name << "* self);" << '\n';
    out << '\n';
  }
  else {
    /* Source: client constructor, free, method implementations */
    out << "/* Client impl: " << service_name << "_client_t */" << '\n';
    out << '\n';

    /* Constructor — create protocol from transport */
    out << client_name << "* " << service_name << "_client_new(thrift_transport_t *transport) {" << '\n';
    out << "    " << client_name << "* self = calloc(1, sizeof(*self));" << '\n';
    out << "    if (self == NULL) return NULL;" << '\n';
    out << "    self->transport = transport;" << '\n';
    out << "    if (thrift_binary_protocol_new(transport, &self->protocol) < 0) { free(self); return NULL; }" << '\n';
    out << '\n';
    for (size_t i = 0; i < functions.size(); ++i) {
      t_function* func = functions[i];
      string method_name = service_name + "_" + to_snake_case(func->get_name());
      out << "    self->" << method_name << " = NULL;" << '\n';
    }
    out << '\n';
    out << "    return self;" << '\n';
    out << "}" << '\n';
    out << '\n';

    /* Free */
    out << "void " << service_name << "_client_free(" << client_name << "* self) {" << '\n';
    out << "    if (self == NULL) return;" << '\n';
    out << "    thrift_transport_t *t = self->transport;" << '\n';
    out << "    free(self);" << '\n';
    out << "    if (t != NULL) thrift_transport_free(t);" << '\n';
    out << "}" << '\n';
    out << '\n';

    /* Method implementations */
    for (size_t i = 0; i < functions.size(); ++i) {
      t_function* func = functions[i];
      string method_name = service_name + "_" + to_snake_case(func->get_name());
      vector<t_field*> args = func->get_arglist()->get_members();
      t_type* ret_type_true = get_true_type(func->get_returntype());
      string ret_type_name = c_c11_type_name(ret_type_true);
      t_type* ret_type = ret_type_true;

      out << "/* Method: " << func->get_name() << " */" << '\n';
      out << "int " << method_name << "(";
      out << client_name << "* self";
      for (size_t j = 0; j < args.size(); ++j) {
        if (j == 0) out << ",";
        else out << ", ";
        t_type* arg_true = get_true_type(args[j]->get_type());
        string atype;
        if (arg_true->is_list() || arg_true->is_set() || arg_true->is_map()) {
          atype = c_c11_container_arg_type(arg_true);
          out << "const " << atype << " *arg_" << to_snake_case(args[j]->get_name());
          out << ", int32_t arg_" << to_snake_case(args[j]->get_name()) << "_size";
        } else {
          atype = c_c11_type_name(arg_true);
          if (atype.find('*') != string::npos || atype.find('[') != string::npos) {
            out << "const " << atype << " arg_" << to_snake_case(args[j]->get_name());
          } else {
            out << "const " << atype << " *arg_" << to_snake_case(args[j]->get_name());
          }
        }
      }
      // Non-void return gets result pointer
      if (!ret_type->is_base_type() ||
          static_cast<t_base_type*>(ret_type)->get_base() != t_base_type::TYPE_VOID) {
        if (!args.empty()) out << ", ";
        // For string/uuid (char*), use * result → char** result → *result = strdup()
        // For primitives (int8_t etc), use * result → int8_t* → *result = tmp
        // For structs, use ** result → struct_t** → *result = tmp (where tmp is struct_t*)
        if (ret_type_name.find('*') != string::npos) {
          out << ret_type_name << "* result";
        } else if (ret_type->is_struct() || ret_type->is_xception()) {
          out << ret_type_name << "** result";
        } else {
          out << ret_type_name << "* result";
        }
      }
      out << ") {" << '\n';

      // Sequence ID tracking
      out << "    static int32_t seqid = 0;" << '\n';
      out << "    ++seqid;" << '\n';

      // Allocate args struct and copy parameters
      string args_snake = to_snake_case(func->get_name());
      out << "    " << args_snake << "_args_t *args = " << args_snake << "_args_alloc();" << '\n';
      out << "    if (args == NULL) return -1;" << '\n';

      for (size_t j = 0; j < args.size(); ++j) {
        t_field* arg = args[j];
        string fn = to_snake_case(arg->get_name());
        t_type* rt = get_true_type(arg->get_type());
        string src = "arg_" + fn;

        if (rt->is_struct() || rt->is_xception()) {
          out << "    args->" << fn << " = " << src << ";" << '\n';
        }
        else if (rt->is_string() || rt->is_uuid()) {
          out << "    args->" << fn << " = strdup(" << src << ");" << '\n';
        }
        else if (rt->is_list() || rt->is_set()) {
          out << "    args->" << fn << " = " << src << ";" << '\n';
          out << "    args->" << fn << "_size = arg_" << fn << "_size;" << '\n';
        }
        else if (rt->is_map()) {
          out << "    args->" << fn << " = " << src << ";" << '\n';
          out << "    args->" << fn << "_size = arg_" << fn << "_size;" << '\n';
        }
        else {
          out << "    if (" << src << " == NULL) {" << '\n';
          out << "        " << args_snake << "_args_free(args);" << '\n';
          out << "        return -1;" << '\n';
          out << "    }" << '\n';
          out << "    args->" << fn << " = *" << src << ";" << '\n';
        }
      }

      // Send message begin + serialize args
      out << "    if (thrift_protocol_write_message_begin(self->protocol, \""
          << func->get_name() << "\", T_CALL, seqid) < 0) {" << '\n';
      out << "        " << args_snake << "_args_free(args);" << '\n';
      out << "        return -1;" << '\n';
      out << "    }" << '\n';
      out << "    if (" << args_snake << "_args_write(args, self->protocol) < 0) {" << '\n';
      out << "        " << args_snake << "_args_free(args);" << '\n';
      out << "        return -1;" << '\n';
      out << "    }" << '\n';

      // Close message and flush
      out << "    if (thrift_protocol_write_message_end(self->protocol) < 0) {" << '\n';
      out << "        " << args_snake << "_args_free(args);" << '\n';
      out << "        return -1;" << '\n';
      out << "    }" << '\n';
      out << "    if (thrift_transport_flush(self->transport) < 0) {" << '\n';
      out << "        " << args_snake << "_args_free(args);" << '\n';
      out << "        return -1;" << '\n';
      out << "    }" << '\n';
      out << "    " << args_snake << "_args_free(args);" << '\n';

      // Read response — use generated _result_read()
      out << '\n';
      out << "    const char *res_msg_name = NULL;" << '\n';
      out << "    t_message_type_t res_msg_type = T_STOP;" << '\n';
      out << "    int32_t res_msg_seqid = 0;" << '\n';
      out << "    if (thrift_protocol_read_message_begin(self->protocol, &res_msg_name, &res_msg_type, &res_msg_seqid) < 0) return -1;" << '\n';
      out << '\n';
      out << "    " << args_snake << "_result_t *res = " << args_snake << "_result_alloc();" << '\n';
      out << "    if (res == NULL) { free((void *)res_msg_name); return -1; }" << '\n';
      out << "    if (" << args_snake << "_result_read(res, self->protocol) < 0) {" << '\n';
      out << "        " << args_snake << "_result_free(res);" << '\n';
      out << "        free((void *)res_msg_name);" << '\n';
      out << "        return -1;" << '\n';
      out << "    }" << '\n';
      out << '\n';
      out << "    if (thrift_protocol_read_message_end(self->protocol) < 0) {" << '\n';
      out << "        " << args_snake << "_result_free(res);" << '\n';
      out << "        return -1;" << '\n';
      out << "    }" << '\n';
      out << '\n';

      // Dispatch based on which field is set in result
      // Build exception bitmask for the "success check" guard
      out << "    int ret = -1;" << '\n';
      out << "    if (res->__isset & 1) {" << '\n';  // success field first
      // For non-void return, write result to output pointer
      if (!ret_type->is_base_type() ||
          static_cast<t_base_type*>(ret_type)->get_base() != t_base_type::TYPE_VOID) {
        out << "        *result = res->_return;" << '\n';
      }
      out << "        ret = 0;" << '\n';
      out << "    }" << '\n';

      // Exception fields
      t_struct* xceptions = func->get_xceptions();
      if (xceptions) {
        vector<t_field*> xcept_vec = xceptions->get_members();
        for (size_t j = 0; j < xcept_vec.size(); ++j) {
          t_field* xf = xcept_vec[j];
          out << "    if (res->__isset & " << (1 << xf->get_key()) << ") {" << '\n';
          out << "        ret = -1;" << '\n';
          out << "    }" << '\n';
        }
      }

      out << "    " << args_snake << "_result_free(res);" << '\n';
      out << "    return ret;" << '\n';
      out << "}" << '\n';
      out << '\n';
    }
  }
}

/* ------------------------------------------------------------------ */
/* Service server                                                      */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_service_server(ostream& out, t_service* tservice) {
  string service_name = to_snake_case(tservice->get_name());
  string server_name = service_name + "_server_t";
  vector<t_function*> functions = tservice->get_functions();

  if (&out == &f_header_) {
    /* Header: declare server struct */
    out << "/* Service: " << tservice->get_name() << " — server */" << '\n';
    out << "typedef struct " << server_name << " {" << '\n';
    out << "    void *user_data;" << '\n';

    for (size_t i = 0; i < functions.size(); ++i) {
      t_function* func = functions[i];
      string handler_name = service_name + "_" + to_snake_case(func->get_name()) + "_handler";
      out << "    int (*" << handler_name << ")(void *user_data, thrift_protocol_t *proto);" << '\n';
    }

    out << "} " << server_name << ";" << '\n';
    out << '\n';

    out << "extern " << server_name << "* " << service_name << "_server_new(void *user_data);" << '\n';
    out << "extern void " << service_name << "_server_free(" << server_name << "* self);" << '\n';

    /* Handler function declarations (used by process function) */
    for (size_t i = 0; i < functions.size(); ++i) {
      t_function* func = functions[i];
      string handler_name = service_name + "_" + to_snake_case(func->get_name()) + "_handler";
      out << "extern int " << handler_name << "(void *user_data, thrift_protocol_t *proto);" << '\n';
    }
    out << '\n';
  }
  else {
    /* Source: server constructor, free */
    out << "/* Server impl: " << server_name << " */" << '\n';
    out << '\n';

    out << server_name << "* " << service_name << "_server_new(void *user_data) {" << '\n';
    out << "    " << server_name << "* self = calloc(1, sizeof(*self));" << '\n';
    out << "    if (self == NULL) return NULL;" << '\n';
    out << "    self->user_data = user_data;" << '\n';
    out << '\n';
    for (size_t i = 0; i < functions.size(); ++i) {
      out << "    self->" << service_name << "_" << to_snake_case(functions[i]->get_name())
          << "_handler = NULL;" << '\n';
    }
    out << '\n';
    out << "    return self;" << '\n';
    out << "}" << '\n';
    out << '\n';

    out << "void " << service_name << "_server_free(" << server_name << "* self) {" << '\n';
    out << "    if (self == NULL) return;" << '\n';
    out << "    free(self);" << '\n';
    out << "}" << '\n';
    out << '\n';
  }
}

/* ------------------------------------------------------------------ */
/* Service process function                                            */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_service_process_function(ostream& out, t_service* tservice) {
  string service_name = to_snake_case(tservice->get_name());
  vector<t_function*> functions = tservice->get_functions();

  out << "/* Process function: " << service_name << " */" << '\n';
  out << "int " << service_name << "_process(thrift_protocol_t *protocol, " << service_name
      << "_server_t *server) {" << '\n';
  out << "    if (protocol == NULL || server == NULL) return -1;" << '\n';
  out << '\n';

  /* Read message begin */
  out << "    const char *msg_name = NULL;" << '\n';
  out << "    t_message_type_t msg_type = T_CALL;" << '\n';
  out << "    int32_t msg_seqid = 0;" << '\n';
  out << "    if (thrift_protocol_read_message_begin(protocol, &msg_name, &msg_type, &msg_seqid) < 0) return -1;" << '\n';
  out << '\n';

  /* Dispatch by method name */
  out << "    if (msg_name != NULL) {" << '\n';

  for (size_t i = 0; i < functions.size(); ++i) {
    t_function* func = functions[i];
    string handler_name = service_name + "_" + to_snake_case(func->get_name()) + "_handler";

    out << "        if (strcmp(msg_name, \"" << func->get_name() << "\") == 0) {" << '\n';
    out << "            if (" << handler_name << "(server->user_data, protocol) < 0) return -1;" << '\n';
    out << "            return 0;" << '\n';
    out << "        }" << '\n';
  }

  out << "        else {" << '\n';
  out << "            /* Unknown method — skip args struct and return application exception */" << '\n';
  out << "            if (thrift_protocol_skip(protocol, T_STRUCT) < 0) return -1;" << '\n';
  out << "            if (thrift_protocol_write_message_begin(protocol, \"UNKNOWN\", T_EXCEPTION, msg_seqid) < 0) return -1;" << '\n';
  out << "            if (thrift_protocol_write_struct_begin(protocol, \"UNKNOWN_result\") < 0) return -1;" << '\n';
  out << "            if (thrift_protocol_write_field_begin(protocol, \"message\", T_STRING, 1) < 0) return -1;" << '\n';
  out << "            if (thrift_protocol_write_string(protocol, \"Unknown method\") < 0) return -1;" << '\n';
  out << "            if (thrift_protocol_write_field_end(protocol) < 0) return -1;" << '\n';
  out << "            if (thrift_protocol_write_field_stop(protocol) < 0) return -1;" << '\n';
  out << "            if (thrift_protocol_write_struct_end(protocol) < 0) return -1;" << '\n';
  out << "            if (thrift_protocol_write_message_end(protocol) < 0) return -1;" << '\n';
  out << "            return 0;" << '\n';
  out << "        }" << '\n';
  out << "    }" << '\n';
  out << '\n';

  /* Read message end */
  out << "    if (thrift_protocol_read_message_end(protocol) < 0) return -1;" << '\n';
  out << '\n';
  out << "    return 0;" << '\n';
  out << "}" << '\n';
  out << '\n';
}

/* ------------------------------------------------------------------ */
/* Service method _args / _result structs                               */
/* ------------------------------------------------------------------ */

/* Render _args typedef in header */
void t_c_c11_generator::render_service_method_args_struct(ostream& out, t_service* tservice) {
  vector<t_function*> functions = tservice->get_functions();

  for (size_t i = 0; i < functions.size(); ++i) {
    t_function* func = functions[i];
    string method_name = to_snake_case(func->get_name());
    string args_name = method_name + "_args_t";
    string guard = "THRIFT_C_C11_STRUCT_" + to_upper(method_name) + "_ARGS_H";
    vector<t_field*> args = func->get_arglist()->get_members();

    out << "/* Struct: " << method_name << "_args */" << '\n';
    out << "#ifndef " << guard << '\n';
    out << "#define " << guard << '\n';
    out << '\n';

    out << "typedef struct " << args_name << " {" << '\n';
    out << "    int32_t __isset;" << '\n';

    for (size_t j = 0; j < args.size(); ++j) {
      t_field* arg = args[j];
      t_type* real_type = get_true_type(arg->get_type());
      string field_name = to_snake_case(arg->get_name());

      if (real_type->is_struct() || real_type->is_xception()) {
        string tn = c_c11_type_name(real_type);
        out << "    " << tn << "* " << field_name << ";" << '\n';
      }
      else if (real_type->is_list() || real_type->is_set() || real_type->is_map()) {
        string et = c_c11_elem_type(real_type);
        out << "    " << et << "* " << field_name << ";" << '\n';
        out << "    int32_t " << field_name << "_size;" << '\n';
      }
      else if (real_type->is_string() || real_type->is_uuid()) {
        out << "    char* " << field_name << ";" << '\n';
      }
      else {
        string ft = c_c11_type_name(real_type);
        out << "    " << ft << " " << field_name << ";" << '\n';
      }
    }

    out << '\n';
    out << "} " << args_name << ";" << '\n';
    out << '\n';
    out << "extern " << args_name << "* " << method_name << "_args_alloc(void);" << '\n';
    out << "extern void " << method_name << "_args_free(" << args_name << "* self);" << '\n';
    out << "extern int " << method_name << "_args_read(" << args_name << "* self, thrift_protocol_t *proto);" << '\n';
    out << "extern int " << method_name << "_args_write(const " << args_name << "* self, thrift_protocol_t *proto);" << '\n';
    out << '\n';
    out << "#endif /* " << guard << " */" << '\n';
    out << '\n';
  }
}

/* Render _result typedef in header */
void t_c_c11_generator::render_service_method_result_struct(ostream& out, t_service* tservice) {
  vector<t_function*> functions = tservice->get_functions();

  for (size_t i = 0; i < functions.size(); ++i) {
    t_function* func = functions[i];
    string method_name = to_snake_case(func->get_name());
    string result_name = method_name + "_result_t";
    t_type* ret_type_true = get_true_type(func->get_returntype());
    string guard = "THRIFT_C_C11_STRUCT_" + to_upper(method_name) + "_RESULT_H";

    out << "/* Struct: " << method_name << "_result */" << '\n';
    out << "#ifndef " << guard << '\n';
    out << "#define " << guard << '\n';
    out << '\n';

    out << "typedef struct " << result_name << " {" << '\n';
    out << "    int32_t __isset;" << '\n';

    /* Success field */
    if (!ret_type_true->is_base_type() ||
        static_cast<t_base_type*>(ret_type_true)->get_base() != t_base_type::TYPE_VOID) {
      if (ret_type_true->is_string() || ret_type_true->is_uuid()) {
        out << "    char* _return;" << '\n';
      }
      else if (ret_type_true->is_struct() || ret_type_true->is_xception()) {
        string tn = c_c11_type_name(ret_type_true);
        out << "    " << tn << "* _return;" << '\n';
      }
      else {
        string tn = c_c11_type_name(ret_type_true);
        out << "    " << tn << " _return;" << '\n';
      }
    }
    else {
      out << "    /* void return */" << '\n';
    }

    /* Exception fields */
    vector<t_field*> xcepts;
    if (func->get_xceptions() != nullptr) {
      xcepts = func->get_xceptions()->get_members();
    }
    for (size_t j = 0; j < xcepts.size(); ++j) {
      t_field* xf = xcepts[j];
      t_type* xt = get_true_type(xf->get_type());
      string xn = to_snake_case(xf->get_name());
      string tn = c_c11_type_name(xt);
      out << "    " << tn << "* " << xn << ";" << '\n';
    }

    out << '\n';
    out << "} " << result_name << ";" << '\n';
    out << '\n';
    out << "extern " << result_name << "* " << method_name << "_result_alloc(void);" << '\n';
    out << "extern void " << method_name << "_result_free(" << result_name << "* self);" << '\n';
    out << "extern int " << method_name << "_result_read(" << result_name << "* self, thrift_protocol_t *proto);" << '\n';
    out << "extern int " << method_name << "_result_write(const " << result_name << "* self, thrift_protocol_t *proto);" << '\n';
    out << '\n';
    out << "#endif /* " << guard << " */" << '\n';
    out << '\n';
  }
}

/* Helper: emit field write for _args */
void t_c_c11_generator::emit_write_field(ostream& out, t_field* tfield,
                                          const string& source, const string& proto,
                                          bool is_exception) {
  t_type* real_type = get_true_type(tfield->get_type());
  string field_name = to_snake_case(tfield->get_name());
  int fid = static_cast<int>(tfield->get_key());
  string wire_type = c_c11_wire_type(real_type);

  (void)is_exception;

  out << "    if (thrift_protocol_write_field_begin(" << proto << ", \""
      << field_name << "\", " << wire_type << ", " << fid << ") < 0) return -1;" << '\n';

  if (real_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(real_type)->get_base();
    switch (base) {
    case t_base_type::TYPE_I8:
      out << "    if (thrift_protocol_write_byte(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_BOOL:
      out << "    if (thrift_protocol_write_bool(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I16:
      out << "    if (thrift_protocol_write_i16(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I32:
      out << "    if (thrift_protocol_write_i32(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I64:
      out << "    if (thrift_protocol_write_i64(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_DOUBLE:
      out << "    if (thrift_protocol_write_double(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_STRING:
    case t_base_type::TYPE_UUID:
      out << "    if (thrift_protocol_write_string(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    default:
      break;
    }
  }
  else if (real_type->is_enum()) {
    out << "    if (thrift_protocol_write_i32(" << proto << ", " << source << ") < 0) return -1;" << '\n';
  }
  else if (real_type->is_struct() || real_type->is_xception()) {
    string fn = to_snake_case(real_type->get_name()) + "_write";
    out << "    if (" << fn << "(" << source << ", " << proto << ") < 0) return -1;" << '\n';
  }
  /* For containers: use render_field_writer */
  else {
    /* Will be handled by render_field_writer */
  }
}

/* Helper: emit field read for _args and _result */
void t_c_c11_generator::emit_read_field(ostream& out, t_field* tfield,
                                         const string& target, const string& proto,
                                         bool is_exception) {
  t_type* real_type = get_true_type(tfield->get_type());
  string field_name = to_snake_case(tfield->get_name());

  (void)is_exception;
  (void)field_name;

  if (real_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(real_type)->get_base();
    out << "                if (field_type == T_BYTE || field_type == T_BOOL || field_type == T_I16 ||" << '\n';
    out << "                    field_type == T_I32 || field_type == T_I64 || field_type == T_DOUBLE ||" << '\n';
    out << "                    field_type == T_STRING) {" << '\n';

    if (base == t_base_type::TYPE_I8) {
      out << "                    int8_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_byte(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
    }
    else if (base == t_base_type::TYPE_BOOL) {
      out << "                    int8_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_bool(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
    }
    else if (base == t_base_type::TYPE_I16) {
      out << "                    int16_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_i16(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
    }
    else if (base == t_base_type::TYPE_I32) {
      out << "                    int32_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_i32(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
    }
    else if (base == t_base_type::TYPE_I64) {
      out << "                    int64_t tmp = 0;" << '\n';
      out << "                    if (thrift_protocol_read_i64(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
    }
    else if (base == t_base_type::TYPE_DOUBLE) {
      out << "                    double tmp = 0.0;" << '\n';
      out << "                    if (thrift_protocol_read_double(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    " << target << " = tmp;" << '\n';
    }
    else {
      out << "                    const char *tmp = NULL;" << '\n';
      out << "                    if (thrift_protocol_read_string(proto, &tmp) < 0) return -1;" << '\n';
      out << "                    if (tmp != NULL) {" << '\n';
      out << "                        free(" << target << ");" << '\n';
      out << "                        " << target << " = strdup(tmp);" << '\n';
      out << "                    }" << '\n';
    }
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else if (real_type->is_enum()) {
    out << "                if (field_type == T_I32) {" << '\n';
    out << "                    int32_t tmp = 0;" << '\n';
    out << "                    if (thrift_protocol_read_i32(proto, &tmp) < 0) return -1;" << '\n';
    out << "                    " << target << " = tmp;" << '\n';
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else if (real_type->is_struct() || real_type->is_xception()) {
    string struct_name = c_c11_type_name_unqualified(real_type);
    string func_name = struct_name;
    if (func_name.size() >= 2 && func_name.substr(func_name.size() - 2) == "_t") {
      func_name = func_name.substr(0, func_name.size() - 2);
    }
    string full_struct_name = get_struct_type_name(static_cast<t_struct*>(real_type));
    out << "                if (field_type == T_STRUCT) {" << '\n';
    out << "                    " << full_struct_name << "* tmp = " << func_name << "_alloc();" << '\n';
    out << "                    if (tmp == NULL) return -1;" << '\n';
    out << "                    if (" << func_name << "_read(tmp, proto) < 0) {" << '\n';
    out << "                        " << func_name << "_free(tmp);" << '\n';
    out << "                        return -1;" << '\n';
    out << "                    }" << '\n';
    out << "                    " << target << " = tmp;" << '\n';
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else if (real_type->is_list() || real_type->is_set() || real_type->is_map()) {
    /* Defer to render_field_reader for containers */
    render_field_reader(out, tfield, target, is_exception);
    return;
  }
}

/* Render _args alloc/free/read/write in source */
void t_c_c11_generator::render_service_method_args_impl(ostream& out, t_service* tservice) {
  vector<t_function*> functions = tservice->get_functions();

  for (size_t i = 0; i < functions.size(); ++i) {
    t_function* func = functions[i];
    string method_name = to_snake_case(func->get_name());
    string args_name = method_name + "_args_t";
    vector<t_field*> args = func->get_arglist()->get_members();

    /* alloc */
    out << "/* alloc: " << args_name << " */" << '\n';
    out << args_name << "* " << method_name << "_args_alloc(void) {" << '\n';
    out << "    " << args_name << "* self = calloc(1, sizeof(*self));" << '\n';
    out << "    return self;" << '\n';
    out << "}" << '\n';
    out << '\n';

    /* free */
    out << "void " << method_name << "_args_free(" << args_name << "* self) {" << '\n';
    out << "    if (self == NULL) return;" << '\n';
    for (size_t j = 0; j < args.size(); ++j) {
      t_field* arg = args[j];
      t_type* rt = get_true_type(arg->get_type());
      string fn = to_snake_case(arg->get_name());
      if (rt->is_string() || rt->is_uuid()) {
        out << "    free(self->" << fn << ");" << '\n';
        out << "    self->" << fn << " = NULL;" << '\n';
      }
      else if (rt->is_struct() || rt->is_xception()) {
        string sfn = to_snake_case(rt->get_name());
        out << "    if (self->" << fn << ") " << sfn << "_free(self->" << fn << ");" << '\n';
        out << "    self->" << fn << " = NULL;" << '\n';
      }
      else if (rt->is_list() || rt->is_set() || rt->is_map()) {
        out << "    free(self->" << fn << ");" << '\n';
        out << "    self->" << fn << " = NULL;" << '\n';
      }
    }
    out << "    free(self);" << '\n';
    out << "}" << '\n';
    out << '\n';

    /* read */
    out << "/* read: " << method_name << "_args_read */" << '\n';
    out << "int " << method_name << "_args_read(" << args_name << "* self, thrift_protocol_t *proto) {" << '\n';
    out << "    if (self == NULL || proto == NULL) return -1;" << '\n';
    out << '\n';
    out << "    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;" << '\n';
    out << '\n';
    out << "    {" << '\n';
    out << "        const char *field_name = NULL;" << '\n';
    out << "        t_type_t field_type = T_STOP;" << '\n';
    out << "        int16_t field_id = 0;" << '\n';
    out << '\n';
    out << "        while (1) {" << '\n';
    out << "            int bytes = thrift_protocol_read_field_begin(proto, &field_name, &field_type, &field_id);" << '\n';
    out << "            if (bytes < 0) return -1;" << '\n';
    out << "            if (field_type == T_STOP) break;" << '\n';
    out << '\n';
    out << "            switch (field_id) {" << '\n';

    for (size_t j = 0; j < args.size(); ++j) {
      t_field* arg = args[j];
      int fid = static_cast<int>(arg->get_key());
      string fn = to_snake_case(arg->get_name());
      out << "            case " << fid << ": /* " << fn << " */" << '\n';
      emit_read_field(out, arg, "self->" + fn, "proto", false);
      out << "                if (thrift_protocol_read_field_end(proto) < 0) return -1;" << '\n';
      out << "                break;" << '\n';
      out << '\n';
    }

    out << "            default:" << '\n';
    out << "                if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    out << "                if (thrift_protocol_read_field_end(proto) < 0) return -1;" << '\n';
    out << "                break;" << '\n';
    out << "            }" << '\n';
    out << "        }" << '\n';
    out << "    }" << '\n';
    out << '\n';
    out << "    return thrift_protocol_read_struct_end(proto) < 0 ? -1 : 0;" << '\n';
    out << "}" << '\n';
    out << '\n';

    /* write */
    out << "/* write: " << method_name << "_args_write */" << '\n';
    out << "int " << method_name << "_args_write(const " << args_name << "* self, thrift_protocol_t *proto) {" << '\n';
    out << "    if (self == NULL || proto == NULL) return -1;" << '\n';
    out << '\n';
    out << "    if (thrift_protocol_write_struct_begin(proto, \"" << method_name << "_args\") < 0) return -1;" << '\n';
    out << '\n';

    for (size_t j = 0; j < args.size(); ++j) {
      t_field* arg = args[j];
      string fn = to_snake_case(arg->get_name());
      emit_write_field(out, arg, "self->" + fn, "proto", false);
      out << "    if (thrift_protocol_write_field_end(proto) < 0) return -1;" << '\n';
      out << '\n';
    }

    out << "    if (thrift_protocol_write_field_stop(proto) < 0) return -1;" << '\n';
    out << '\n';
    out << "    return thrift_protocol_write_struct_end(proto) < 0 ? -1 : 0;" << '\n';
    out << "}" << '\n';
    out << '\n';
  }
}

/* Render _result alloc/free/read/write in source */
void t_c_c11_generator::render_service_method_result_impl(ostream& out, t_service* tservice) {
  vector<t_function*> functions = tservice->get_functions();

  for (size_t i = 0; i < functions.size(); ++i) {
    t_function* func = functions[i];
    string method_name = to_snake_case(func->get_name());
    string result_name = method_name + "_result_t";
    t_type* ret_type_true = get_true_type(func->get_returntype());

    /* Collect result fields: success + exceptions */
    vector<t_field*> result_fields;
    if (!ret_type_true->is_base_type() ||
        static_cast<t_base_type*>(ret_type_true)->get_base() != t_base_type::TYPE_VOID) {
      /* Create a synthetic field for the success result */
      string success_name = "_return";
      t_field success_field(ret_type_true, success_name, 0);
      result_fields.push_back(&success_field);
    }
    if (func->get_xceptions() != nullptr) {
      vector<t_field*> xcepts = func->get_xceptions()->get_members();
      for (size_t j = 0; j < xcepts.size(); ++j) {
        result_fields.push_back(xcepts[j]);
      }
    }

    /* alloc */
    out << "/* alloc: " << result_name << " */" << '\n';
    out << result_name << "* " << method_name << "_result_alloc(void) {" << '\n';
    out << "    " << result_name << "* self = calloc(1, sizeof(*self));" << '\n';
    out << "    return self;" << '\n';
    out << "}" << '\n';
    out << '\n';

    /* free */
    out << "void " << method_name << "_result_free(" << result_name << "* self) {" << '\n';
    out << "    if (self == NULL) return;" << '\n';

    /* Free _return field */
    if (!ret_type_true->is_base_type() ||
        static_cast<t_base_type*>(ret_type_true)->get_base() != t_base_type::TYPE_VOID) {
      if (ret_type_true->is_string() || ret_type_true->is_uuid()) {
        out << "    free(self->_return);" << '\n';
        out << "    self->_return = NULL;" << '\n';
      }
      else if (ret_type_true->is_struct() || ret_type_true->is_xception()) {
        string sfn = to_snake_case(ret_type_true->get_name());
        out << "    if (self->_return) " << sfn << "_free(self->_return);" << '\n';
        out << "    self->_return = NULL;" << '\n';
      }
    }

    /* Free exception fields */
    for (size_t j = 0; j < result_fields.size(); ++j) {
      t_field* rf = result_fields[j];
      if (rf->get_key() == 0) continue; /* skip success field */
      t_type* xt = get_true_type(rf->get_type());
      string xf = to_snake_case(rf->get_name());
      string xs = to_snake_case(xt->get_name());
      out << "    if (self->" << xf << ") " << xs << "_free(self->" << xf << ");" << '\n';
      out << "    self->" << xf << " = NULL;" << '\n';
    }

    out << "    free(self);" << '\n';
    out << "}" << '\n';
    out << '\n';

    /* read */
    out << "/* read: " << method_name << "_result_read */" << '\n';
    out << "int " << method_name << "_result_read(" << result_name << "* self, thrift_protocol_t *proto) {" << '\n';
    out << "    if (self == NULL || proto == NULL) return -1;" << '\n';
    out << '\n';
    out << "    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;" << '\n';
    out << '\n';
    out << "    {" << '\n';
    out << "        const char *field_name = NULL;" << '\n';
    out << "        t_type_t field_type = T_STOP;" << '\n';
    out << "        int16_t field_id = 0;" << '\n';
    out << '\n';
    out << "        while (1) {" << '\n';
    out << "            int bytes = thrift_protocol_read_field_begin(proto, &field_name, &field_type, &field_id);" << '\n';
    out << "            if (bytes < 0) return -1;" << '\n';
    out << "            if (field_type == T_STOP) break;" << '\n';
    out << '\n';
    out << "            switch (field_id) {" << '\n';

    for (size_t j = 0; j < result_fields.size(); ++j) {
      t_field* rf = result_fields[j];
      int fid = static_cast<int>(rf->get_key());
      string fn = to_snake_case(rf->get_name());
      out << "            case " << fid << ": /* " << fn << " */" << '\n';
      emit_read_field(out, rf, "self->" + fn, "proto", false);
      out << "                self->__isset |= (1 << " << fid << ");" << '\n';
      out << "                if (thrift_protocol_read_field_end(proto) < 0) return -1;" << '\n';
      out << "                break;" << '\n';
      out << '\n';
    }

    out << "            default:" << '\n';
    out << "                if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
    out << "                if (thrift_protocol_read_field_end(proto) < 0) return -1;" << '\n';
    out << "                break;" << '\n';
    out << "            }" << '\n';
    out << "        }" << '\n';
    out << "    }" << '\n';
    out << '\n';
    out << "    return thrift_protocol_read_struct_end(proto) < 0 ? -1 : 0;" << '\n';
    out << "}" << '\n';
    out << '\n';

    /* write */
    out << "/* write: " << method_name << "_result_write */" << '\n';
    out << "int " << method_name << "_result_write(const " << result_name << "* self, thrift_protocol_t *proto) {" << '\n';
    out << "    if (self == NULL || proto == NULL) return -1;" << '\n';
    out << '\n';
    out << "    if (thrift_protocol_write_struct_begin(proto, \"" << method_name << "_result\") < 0) return -1;" << '\n';
    out << '\n';

    for (size_t j = 0; j < result_fields.size(); ++j) {
      t_field* rf = result_fields[j];
      int fid = static_cast<int>(rf->get_key());
      string fn = to_snake_case(rf->get_name());
      emit_write_field(out, rf, "self->" + fn, "proto", false);
      out << "    if (thrift_protocol_write_field_end(proto) < 0) return -1;" << '\n';
      out << '\n';
    }

    out << "    if (thrift_protocol_write_field_stop(proto) < 0) return -1;" << '\n';
    out << '\n';
    out << "    return thrift_protocol_write_struct_end(proto) < 0 ? -1 : 0;" << '\n';
    out << "}" << '\n';
    out << '\n';
  }
}

/* ------------------------------------------------------------------ */
/* Container element readers                                            */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_container_element_reader(ostream& out, t_type* elem_type,
                                                         const string& target, const string& proto, int indent_level) {
  elem_type = get_true_type(elem_type);
  string ind = indent_str(indent_level);

  if (elem_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(elem_type)->get_base();
    switch (base) {
    case t_base_type::TYPE_BOOL:
    case t_base_type::TYPE_I8:
      out << ind << "    { int8_t tmp = 0; if (thrift_protocol_read_byte(proto, &tmp) < 0) return -1; "
          << target << "[i] = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_I16:
      out << ind << "    { int16_t tmp = 0; if (thrift_protocol_read_i16(proto, &tmp) < 0) return -1; "
          << target << "[i] = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_I32:
      out << ind << "    { int32_t tmp = 0; if (thrift_protocol_read_i32(proto, &tmp) < 0) return -1; "
          << target << "[i] = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_I64:
      out << ind << "    { int64_t tmp = 0; if (thrift_protocol_read_i64(proto, &tmp) < 0) return -1; "
          << target << "[i] = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_DOUBLE:
      out << ind << "    { double tmp = 0.0; if (thrift_protocol_read_double(proto, &tmp) < 0) return -1; "
          << target << "[i] = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_STRING:
    case t_base_type::TYPE_UUID:
      out << ind << "    { const char *tmp = NULL; if (thrift_protocol_read_string(proto, &tmp) < 0) return -1; "
          << target << "[i] = strdup(tmp); }" << '\n';
      break;
    default:
      out << ind << "    (void)tmp_i" << ';' << '\n'; // no-op placeholder
      break;
    }
  }
  else if (elem_type->is_enum()) {
    out << ind << "    { int32_t tmp = 0; if (thrift_protocol_read_i32(proto, &tmp) < 0) return -1; "
        << target << "[i] = (typeof(" << target << "[i]))tmp; }" << '\n';
  }
  else if (elem_type->is_struct() || elem_type->is_xception()) {
    string struct_name = c_c11_type_name_unqualified(elem_type);
    string func_name = struct_name;
    if (func_name.size() >= 2 && func_name.substr(func_name.size() - 2) == "_t") {
      func_name = func_name.substr(0, func_name.size() - 2);
    }
    string full_struct = get_struct_type_name(static_cast<t_struct*>(elem_type));
    out << ind << "    {" << '\n';
    out << ind << "        " << full_struct << "* tmp = " << func_name << "_alloc();" << '\n';
    out << ind << "        if (tmp == NULL) return -1;" << '\n';
    out << ind << "        if (" << func_name << "_read(tmp, proto) < 0) {" << '\n';
    out << ind << "            " << func_name << "_free(tmp);" << '\n';
    out << ind << "            return -1;" << '\n';
    out << ind << "        }" << '\n';
    out << ind << "        " << target << "[i] = tmp;" << '\n';
    out << ind << "    }" << '\n';
  }
  else {
    // Nested containers — skip for now
    out << ind << "    if (thrift_protocol_skip(proto, T_LIST) < 0) return -1;" << '\n';
  }
}

void t_c_c11_generator::render_map_element_reader(ostream& out, t_map* tmap, const string& target, const string& proto) {
  t_type* key_type = get_true_type(tmap->get_key_type());
  t_type* val_type = get_true_type(tmap->get_val_type());

  out << "                if (field_type == T_MAP) {" << '\n';
  out << "                    t_type_t map_kt = T_STOP, map_vt = T_STOP;" << '\n';
  out << "                    size_t map_len = 0;" << '\n';
  out << "                    if (thrift_protocol_read_map_begin(proto, &map_kt, &map_vt, &map_len) < 0) return -1;" << '\n';
  out << "                    " << target << " = map_len > 0 ? calloc(map_len, sizeof(*" << target << ")) : NULL;" << '\n';
  out << "                    " << target << "_size = (int32_t)map_len;" << '\n';
  out << "                    for (int32_t i = 0; i < (int32_t)map_len; ++i) {" << '\n';

  // Read key
  out << "                        /* read key */" << '\n';
  render_map_key_reader(out, key_type, "(" + target + ")[i].key", "proto");

  // Read value
  out << "                        /* read value */" << '\n';
  render_map_val_reader(out, val_type, "(" + target + ")[i].value", "proto");

  out << "                    }" << '\n';
  out << "                    if (thrift_protocol_read_map_end(proto) < 0) {" << '\n';
  out << "                        free(" << target << ");" << '\n';
  out << "                        return -1;" << '\n';
  out << "                    }" << '\n';
  out << "                }" << '\n';
  out << "                else {" << '\n';
  out << "                    if (thrift_protocol_skip(proto, field_type) < 0) return -1;" << '\n';
  out << "                }" << '\n';
}

void t_c_c11_generator::render_map_key_reader(ostream& out, t_type* key_type, const string& target, const string& proto) {
  key_type = get_true_type(key_type);
  t_base_type::t_base base = t_base_type::TYPE_I32; // default
  if (key_type->is_base_type()) {
    base = static_cast<t_base_type*>(key_type)->get_base();
  }

  switch (base) {
  case t_base_type::TYPE_BOOL:
  case t_base_type::TYPE_I8:
    out << "        { int8_t tmp = 0; if (thrift_protocol_read_byte(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
    break;
  case t_base_type::TYPE_I16:
    out << "        { int16_t tmp = 0; if (thrift_protocol_read_i16(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
    break;
  case t_base_type::TYPE_I32:
    out << "        { int32_t tmp = 0; if (thrift_protocol_read_i32(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
    break;
  case t_base_type::TYPE_I64:
    out << "        { int64_t tmp = 0; if (thrift_protocol_read_i64(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
    break;
  case t_base_type::TYPE_DOUBLE:
    out << "        { double tmp = 0.0; if (thrift_protocol_read_double(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
    break;
  case t_base_type::TYPE_STRING:
    out << "        { const char *tmp = NULL; if (thrift_protocol_read_string(proto, &tmp) < 0) return -1; " << target << " = strdup(tmp); }" << '\n';
    break;
  default:
    out << "        (void)0;" << '\n';
    break;
  }
}

void t_c_c11_generator::render_map_val_reader(ostream& out, t_type* val_type, const string& target, const string& proto) {
  val_type = get_true_type(val_type);

  if (val_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(val_type)->get_base();
    switch (base) {
    case t_base_type::TYPE_BOOL:
    case t_base_type::TYPE_I8:
      out << "        { int8_t tmp = 0; if (thrift_protocol_read_byte(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_I16:
      out << "        { int16_t tmp = 0; if (thrift_protocol_read_i16(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_I32:
      out << "        { int32_t tmp = 0; if (thrift_protocol_read_i32(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_I64:
      out << "        { int64_t tmp = 0; if (thrift_protocol_read_i64(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_DOUBLE:
      out << "        { double tmp = 0.0; if (thrift_protocol_read_double(proto, &tmp) < 0) return -1; " << target << " = tmp; }" << '\n';
      break;
    case t_base_type::TYPE_STRING:
    case t_base_type::TYPE_UUID:
      out << "        { const char *tmp = NULL; if (thrift_protocol_read_string(proto, &tmp) < 0) return -1; " << target << " = strdup(tmp); }" << '\n';
      break;
    default:
      out << "        (void)0;" << '\n';
      break;
    }
  }
  else if (val_type->is_enum()) {
    out << "        { int32_t tmp = 0; if (thrift_protocol_read_i32(proto, &tmp) < 0) return -1; " << target << " = (typeof(" << target << "))tmp; }" << '\n';
  }
  else if (val_type->is_list() || val_type->is_set()) {
    render_container_element_reader(out, val_type, target, "proto", 4);
  }
  else if (val_type->is_map()) {
    render_map_element_reader(out, static_cast<t_map*>(val_type), target, "proto");
  }
  else if (val_type->is_struct() || val_type->is_xception()) {
    string elem_name = c_c11_type_name_unqualified(val_type);
    string func_name = elem_name;
    if (func_name.size() >= 2 && func_name.substr(func_name.size() - 2) == "_t") {
      func_name = func_name.substr(0, func_name.size() - 2);
    }
    out << "        {" << '\n';
    out << "            " << elem_name << "* tmp = " << func_name << "_alloc();" << '\n';
    out << "            if (tmp == NULL) return -1;" << '\n';
    out << "            if (" << func_name << "_read(tmp, proto) < 0) {" << '\n';
    out << "                " << func_name << "_free(tmp);" << '\n';
    out << "                return -1;" << '\n';
    out << "            }" << '\n';
    out << "            " << target << " = tmp;" << '\n';
    out << "        }" << '\n';
  }
}

/* ------------------------------------------------------------------ */
/* Container element writers                                            */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::render_container_element_writer(ostream& out, t_type* elem_type,
                                                         const string& source, const string& proto, int indent_level) {
  elem_type = get_true_type(elem_type);
  string ind = indent_str(indent_level);

  if (elem_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(elem_type)->get_base();
    switch (base) {
    case t_base_type::TYPE_BOOL:
    case t_base_type::TYPE_I8:
      out << ind << "    if (thrift_protocol_write_byte(" << proto << ", " << source << "[i]) < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I16:
      out << ind << "    if (thrift_protocol_write_i16(" << proto << ", " << source << "[i]) < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I32:
      out << ind << "    if (thrift_protocol_write_i32(" << proto << ", " << source << "[i]) < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I64:
      out << ind << "    if (thrift_protocol_write_i64(" << proto << ", " << source << "[i]) < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_DOUBLE:
      out << ind << "    if (thrift_protocol_write_double(" << proto << ", " << source << "[i]) < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_STRING:
    case t_base_type::TYPE_UUID:
      out << ind << "    if (thrift_protocol_write_string(" << proto << ", " << source << "[i]) < 0) return -1;" << '\n';
      break;
    default:
      out << ind << "    (void)0;" << '\n';
      break;
    }
  }
  else if (elem_type->is_enum()) {
    out << ind << "    if (thrift_protocol_write_i32(" << proto << ", (int32_t)" << source << "[i]) < 0) return -1;" << '\n';
  }
  else if (elem_type->is_struct() || elem_type->is_xception()) {
    string func_name = to_snake_case(elem_type->get_name()) + "_write";
    out << ind << "    if (" << func_name << "(" << source << "[i], " << proto << ") < 0) return -1;" << '\n';
  }
  else {
    out << ind << "    (void)0;" << '\n';
  }
}

void t_c_c11_generator::render_map_element_writer(ostream& out, t_map* tmap, const string& source,
                                                   const string& proto) {
  t_type* key_type = get_true_type(tmap->get_key_type());
  t_type* val_type = get_true_type(tmap->get_val_type());

  out << "    if (thrift_protocol_write_map_begin(" << proto << ", "
      << c_c11_wire_type(key_type) << ", " << c_c11_wire_type(val_type) << ", " << source << "_size) < 0) return -1;" << '\n';
  out << "    for (int32_t i = 0; i < " << source << "_size; ++i) {" << '\n';
  out << "        if (thrift_protocol_write_field_begin(" << proto << ", \"key\", "
      << c_c11_wire_type(key_type) << ", 1) < 0) return -1;" << '\n';
  out << "        if (thrift_protocol_write_field_begin(" << proto << ", \"value\", "
      << c_c11_wire_type(val_type) << ", 2) < 0) return -1;" << '\n';

  // Write key
  {
    string elem_access = "(" + source + ")[i].key";
    render_map_key_writer(out, key_type, elem_access, proto);
  }
  // Write value
  {
    string elem_access = "(" + source + ")[i].value";
    render_map_val_writer(out, val_type, elem_access, proto);
  }

  out << "        if (thrift_protocol_write_field_end(" << proto << ") < 0) return -1;" << '\n';
  out << "        if (thrift_protocol_write_field_end(" << proto << ") < 0) return -1;" << '\n';
  out << "    }" << '\n';
  out << "    if (thrift_protocol_write_map_end(" << proto << ") < 0) return -1;" << '\n';
}

void t_c_c11_generator::render_map_key_writer(ostream& out, t_type* key_type, const string& source, const string& proto) {
  key_type = get_true_type(key_type);
  if (key_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(key_type)->get_base();
    switch (base) {
    case t_base_type::TYPE_BOOL:
    case t_base_type::TYPE_I8:
      out << "    if (thrift_protocol_write_byte(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I16:
      out << "    if (thrift_protocol_write_i16(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I32:
      out << "    if (thrift_protocol_write_i32(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I64:
      out << "    if (thrift_protocol_write_i64(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_DOUBLE:
      out << "    if (thrift_protocol_write_double(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_STRING:
      out << "    if (thrift_protocol_write_string(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    default:
      break;
    }
  }
}

void t_c_c11_generator::render_map_val_writer(ostream& out, t_type* val_type, const string& source, const string& proto) {
  val_type = get_true_type(val_type);
  if (val_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(val_type)->get_base();
    switch (base) {
    case t_base_type::TYPE_BOOL:
    case t_base_type::TYPE_I8:
      out << "    if (thrift_protocol_write_byte(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I16:
      out << "    if (thrift_protocol_write_i16(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I32:
      out << "    if (thrift_protocol_write_i32(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I64:
      out << "    if (thrift_protocol_write_i64(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_DOUBLE:
      out << "    if (thrift_protocol_write_double(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_STRING:
      out << "    if (thrift_protocol_write_string(" << proto << ", " << source << ") < 0) return -1;" << '\n';
      break;
    default:
      break;
    }
  }
}

/* ------------------------------------------------------------------ */
/* Service argument writer / success reader                             */
/* ------------------------------------------------------------------ */

void t_c_c11_generator::emit_write_arg(ostream& out, t_field* arg, const string& source) {
  t_type* real_type = get_true_type(arg->get_type());

  if (real_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(real_type)->get_base();
    switch (base) {
    case t_base_type::TYPE_BOOL:
    case t_base_type::TYPE_I8:
      out << "    if (thrift_protocol_write_byte(self->protocol, *" << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I16:
      out << "    if (thrift_protocol_write_i16(self->protocol, *" << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I32:
      out << "    if (thrift_protocol_write_i32(self->protocol, *" << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_I64:
      out << "    if (thrift_protocol_write_i64(self->protocol, *" << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_DOUBLE:
      out << "    if (thrift_protocol_write_double(self->protocol, *" << source << ") < 0) return -1;" << '\n';
      break;
    case t_base_type::TYPE_STRING:
    case t_base_type::TYPE_UUID:
      out << "    if (thrift_protocol_write_string(self->protocol, " << source << ") < 0) return -1;" << '\n';
      break;
    default:
      break;
    }
  }
  else if (real_type->is_enum()) {
    out << "    if (thrift_protocol_write_i32(self->protocol, (int32_t)*" << source << ") < 0) return -1;" << '\n';
  }
  else if (real_type->is_struct() || real_type->is_xception()) {
    string func_name = to_snake_case(real_type->get_name()) + "_write";
    out << "    if (" << func_name << "(" << source << ", self->protocol) < 0) return -1;" << '\n';
  }
  else if (real_type->is_list()) {
    t_type* elem = static_cast<t_list*>(real_type)->get_elem_type();
    string elem_type_name = c_c11_elem_type(real_type);
    out << "    if (thrift_protocol_write_list_begin(self->protocol, "
        << c_c11_wire_type(elem) << ", (size_t)" << source << "_size) < 0) return -1;" << '\n';
    out << "    for (int32_t i = 0; i < " << source << "_size; ++i) {" << '\n';
    render_container_element_writer(out, elem, source, "self->protocol", 6);
    out << "    }" << '\n';
    out << "    if (thrift_protocol_write_list_end(self->protocol) < 0) return -1;" << '\n';
  }
  else if (real_type->is_set()) {
    t_type* elem = static_cast<t_set*>(real_type)->get_elem_type();
    out << "    if (thrift_protocol_write_set_begin(self->protocol, "
        << c_c11_wire_type(elem) << ", (size_t)" << source << "_size) < 0) return -1;" << '\n';
    out << "    for (int32_t i = 0; i < " << source << "_size; ++i) {" << '\n';
    render_container_element_writer(out, elem, source, "self->protocol", 6);
    out << "    }" << '\n';
    out << "    if (thrift_protocol_write_set_end(self->protocol) < 0) return -1;" << '\n';
  }
  else if (real_type->is_map()) {
    render_map_element_writer(out, static_cast<t_map*>(real_type), source, "self->protocol");
  }
}

void t_c_c11_generator::emit_read_success(ostream& out, t_type* ret_type,
                                          const string& ret_type_name, const string& first_flag) {
  (void)first_flag;
  if (ret_type->is_base_type()) {
    t_base_type::t_base base = static_cast<t_base_type*>(ret_type)->get_base();
    string read_func;
    switch (base) {
    case t_base_type::TYPE_BOOL:
    case t_base_type::TYPE_I8:
      read_func = "thrift_protocol_read_byte";
      break;
    case t_base_type::TYPE_I16:
      read_func = "thrift_protocol_read_i16";
      break;
    case t_base_type::TYPE_I32:
      read_func = "thrift_protocol_read_i32";
      break;
    case t_base_type::TYPE_I64:
      read_func = "thrift_protocol_read_i64";
      break;
    case t_base_type::TYPE_DOUBLE:
      read_func = "thrift_protocol_read_double";
      break;
    case t_base_type::TYPE_STRING:
    case t_base_type::TYPE_UUID:
      // String return: read into const char*, then strdup
      out << "                if (res_field_type == T_STRING) {" << '\n';
      out << "                    if (res_first_success) {" << '\n';
      out << "                        const char *tmp = NULL;" << '\n';
      out << "                        if (thrift_protocol_read_string(self->protocol, &tmp) < 0) return -1;" << '\n';
      out << "                        if (tmp != NULL) {" << '\n';
      out << "                            *result = strdup(tmp);" << '\n';
      out << "                        }" << '\n';
      out << "                        res_first_success = 0;" << '\n';
      out << "                    }" << '\n';
      out << "                    else {" << '\n';
      out << "                        if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
      out << "                    }" << '\n';
      out << "                }" << '\n';
      out << "                else {" << '\n';
      out << "                    if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
      return;
    case t_base_type::TYPE_VOID:
      // Void return — skip the field, don't assign to result
      out << "                if (res_field_type == T_STRUCT || res_field_type == T_VOID) {" << '\n';
      out << "                    if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
      out << "                else {" << '\n';
      out << "                    if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
      out << "                }" << '\n';
      return;
    default:
      break;
    }

    out << "                if (res_field_type == ";
    t_type* wt = get_true_type(ret_type);
    out << c_c11_wire_type_value(wt) << ") {" << '\n';
    out << "                    if (res_first_success) {" << '\n';
    out << "                        " << ret_type_name << " tmp = 0;" << '\n';
    out << "                        if (" << read_func << "(self->protocol, &tmp) < 0) return -1;" << '\n';
    out << "                        *result = tmp;" << '\n';
    out << "                        res_first_success = 0;" << '\n';
    out << "                    }" << '\n';
    out << "                    else {" << '\n';
    out << "                        if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
    out << "                    }" << '\n';
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else if (ret_type->is_struct() || ret_type->is_xception()) {
    string struct_name = c_c11_type_name_unqualified(ret_type);
    string func_name = struct_name;
    if (func_name.size() >= 2 && func_name.substr(func_name.size() - 2) == "_t") {
      func_name = func_name.substr(0, func_name.size() - 2);
    }
    out << "                if (res_field_type == T_STRUCT) {" << '\n';
    out << "                    if (res_first_success) {" << '\n';
    out << "                        " << struct_name << "* tmp = " << func_name << "_alloc();" << '\n';
    out << "                        if (tmp == NULL) return -1;" << '\n';
    out << "                        if (" << func_name << "_read(tmp, self->protocol) < 0) {" << '\n';
    out << "                            " << func_name << "_free(tmp);" << '\n';
    out << "                            return -1;" << '\n';
    out << "                        }" << '\n';
    out << "                        *result = tmp;" << '\n';
    out << "                        res_first_success = 0;" << '\n';
    out << "                    }" << '\n';
    out << "                    else {" << '\n';
    out << "                        if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
    out << "                    }" << '\n';
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else if (ret_type->is_enum()) {
    out << "                if (res_field_type == T_I32) {" << '\n';
    out << "                    if (res_first_success) {" << '\n';
    out << "                        int32_t tmp = 0;" << '\n';
    out << "                        if (thrift_protocol_read_i32(self->protocol, &tmp) < 0) return -1;" << '\n';
    out << "                        *result = (" << ret_type_name << ")tmp;" << '\n';
    out << "                        res_first_success = 0;" << '\n';
    out << "                    }" << '\n';
    out << "                    else {" << '\n';
    out << "                        if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
    out << "                    }" << '\n';
    out << "                }" << '\n';
    out << "                else {" << '\n';
    out << "                    if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
    out << "                }" << '\n';
  }
  else {
    out << "                (void)res_field_id;" << '\n';
    out << "                if (thrift_protocol_skip(self->protocol, res_field_type) < 0) return -1;" << '\n';
  }
}

/* ------------------------------------------------------------------ */
/* Registration                                                        */
/* ------------------------------------------------------------------ */

THRIFT_REGISTER_GENERATOR(c_c11, "C99/C11", "\n")
