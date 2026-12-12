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

#ifndef T_C_C11_GENERATOR_H
#define T_C_C11_GENERATOR_H

#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <set>
#include <map>

#include "thrift/generate/t_generator.h"
#include "thrift/platform.h"
#include "thrift/version.h"

using std::map;
using std::ostream;
using std::ostringstream;
using std::string;
using std::set;
using std::vector;

/**
 * C99/C11 code generator.
 *
 * Generates one header + one source file per .thrift program.
 * Output directory: gen-c_c11/
 */
class t_c_c11_generator : public t_generator {
public:
  t_c_c11_generator(t_program* program,
                    const map<string, string>& parsed_options,
                    const string& option_string)
    : t_generator(program) {
    (void)parsed_options;
    (void)option_string;

    out_dir_base_ = "gen-c_c11";
  }

  /**
   * Init and close methods
   */
  void init_generator() override;
  void close_generator() override;
  string display_name() const override;

  /**
   * Program-level generation functions
   */
  void generate_typedef(t_typedef* ttypedef) override;
  void generate_enum(t_enum* tenum) override;
  void generate_const(t_const* tconst) override;
  void generate_struct(t_struct* tstruct) override;
  void generate_xception(t_struct* txception) override;
  void generate_service(t_service* tservice) override;

  /**
   * Type mapping helpers
   */
  string c_c11_type_name(t_type* ttype);
  string c_c11_type_name_unqualified(t_type* ttype);
  string c_c11_wire_type(t_type* ttype);
  string c_c11_wire_type_value(t_type* ttype);
  string c_c11_elem_type(t_type* ttype);
  string c_c11_map_elem_struct(t_map* tmap);
  string c_c11_const_value(t_type* ttype, t_const_value* value);
  string c_c11_escape_string(const string& str);

  /**
   * Struct rendering
   */
  void render_struct_definition(ostream& out, t_struct* tstruct);
  void render_struct_reader(ostream& out, t_struct* tstruct, const string& func_name,
                            bool is_exception);
  void render_struct_writer(ostream& out, t_struct* tstruct, const string& func_name);
  void render_struct_alloc(ostream& out, t_struct* tstruct, const string& type_name);
  void render_struct_free(ostream& out, t_struct* tstruct, const string& type_name);
  void render_struct_vtable(ostream& out, t_struct* tstruct, const string& type_name)
    { (void)out; (void)tstruct; (void)type_name; }

  /**
   * Enum rendering
   */
  void render_enum_definition(ostream& out, t_enum* tenum);
  void render_enum_wire_value(ostream& out, t_enum* tenum);

  /**
   * Service rendering
   */
  void render_service_client(ostream& out, t_service* tservice);
  void render_service_server(ostream& out, t_service* tservice);
  void render_service_process_function(ostream& out, t_service* tservice);
  void render_service_method_args_struct(ostream& out, t_service* tservice);
  void render_service_method_result_struct(ostream& out, t_service* tservice);
  void render_service_method_args_impl(ostream& out, t_service* tservice);
  void render_service_method_result_impl(ostream& out, t_service* tservice);
  void emit_write_field(ostream& out, t_field* tfield, const string& source,
                         const string& proto, bool is_exception);
  void emit_read_field(ostream& out, t_field* tfield, const string& target,
                        const string& proto, bool is_exception);

private:
  /**
   * File streams — one header, one source per program
   */
  ofstream_with_content_based_conditional_update f_header_;
  ofstream_with_content_based_conditional_update f_source_;

  /**
   * Collected includes from cross-program references
   */
  set<string> includes_;

  /**
   * Helper: convert a C identifier to uppercase for include guards
   */
  static string to_upper(const string& in);

  /**
   * Helper: convert a C identifier to snake_case (from CamelCase)
   */
  static string to_snake_case(const string& in);

  /**
   * Helper: get the output path for a cross-program reference
   */
  string get_include_path(const string& program_name);

  /**
   * Helper: check if a field type needs a cross-program include
   */
  void collect_includes_for_type(t_type* ttype);

  /**
   * Helper: emit container typedefs (maps/lists/sets) to header
   */
  void emit_container_typedefs(ostream& out);

  /**
   * Helper: emit struct forward declarations to header
   */
  void emit_struct_fwd_decls(ostream& out);

  /**
   * Helper: emit enum typedefs to header
   */
  void emit_enums(ostream& out);

  /**
   * Helper: emit map element struct typedefs to header
   */
  void emit_all_map_elem_structs(ostream& out);

  /**
   * Helper: get the actual array element type for container function arguments
   */
  string c_c11_container_arg_type(t_type* ttype);

  /**
   * Helper: collect cross-program includes from all types in the program
   */
  void collect_all_includes();

  /**
   * Helper: generate field read for a single field
   */
  void render_field_reader(ostream& out, t_field* tfield, const string& target,
                           bool is_exception);

  /**
   * Helper: generate field write for a single field
   */
  void render_field_writer(ostream& out, t_field* tfield, const string& source,
                           bool is_exception);

  /**
   * Helper: generate container element read
   */
  void render_container_element_reader(ostream& out, t_type* elem_type, const string& target,
                                       const string& proto, int indent_level);

  /**
   * Helper: generate container element write
   */
  void render_container_element_writer(ostream& out, t_type* elem_type, const string& source,
                                       const string& proto, int indent_level);

  /**
   * Helper: generate map element read
   */
  void render_map_element_reader(ostream& out, t_map* tmap, const string& target, const string& proto);

  /**
   * Helper: generate map element write
   */
  void render_map_element_writer(ostream& out, t_map* tmap, const string& source, const string& proto);

  /**
   * Helper: generate map key reader code
   */
  void render_map_key_reader(ostream& out, t_type* key_type, const string& target, const string& proto);

  /**
   * Helper: generate map value reader code
   */
  void render_map_val_reader(ostream& out, t_type* val_type, const string& target, const string& proto);

  /**
   * Helper: generate map key writer code
   */
  void render_map_key_writer(ostream& out, t_type* key_type, const string& source, const string& proto);

  /**
   * Helper: generate map value writer code
   */
  void render_map_val_writer(ostream& out, t_type* val_type, const string& source, const string& proto);

  /**
   * Helper: generate argument write code
   */
  void emit_write_arg(ostream& out, t_field* arg, const string& source);

  /**
   * Helper: generate success field read code
   */
  void emit_read_success(ostream& out, t_type* ret_type, const string& ret_type_name, const string& first_flag);

  /**
   * Helper: indent with spaces
   */
  string indent_str(int level) const {
    string result;
    for (int i = 0; i < level; ++i) {
      result += "  ";
    }
    return result;
  }

  /**
   * Helper: get struct type name with program prefix if cross-program
   */
  string get_struct_type_name(t_struct* tstruct);

  /**
   * Helper: get enum type name with program prefix if cross-program
   */
  string get_enum_type_name(t_enum* tenum);

  /**
   * Helper: render a constant value for C11
   */
  void render_const_value(ostream& out, const string& name, t_type* type,
                          t_const_value* value);
};

#endif /* T_C_C11_GENERATOR_H */
