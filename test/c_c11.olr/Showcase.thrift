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

namespace cpp showcase
namespace c_c11 showcase

/**
 * Data type enum for showcase demo
 */
enum DataKind {
  NUMBER = 1,
  WORD   = 2
}

/**
 * Echo request struct — contains all Thrift data types
 */
struct EchoArg {
  1:  string       str_val
  2:  list<i32>    list_val
  3:  list<string> list_str
  4:  set<i32>     set_val
  5:  map<i32, i32> map_val
  6:  i64          i64_val
  7:  double       double_val
  8:  bool         bool_val
  9:  byte         byte_val
  10: i32          i32_val
  11: i16          i16_val
  12: DataKind     enum_val
}

/**
 * Echo response — echoes back the EchoArg data plus computed sum
 */
struct EchoResult {
  1: EchoArg echo_arg
  2: i32     computed_sum
}

/**
 * Stats request struct
 */
struct StatsArg {
  1: string       str_val
  2: list<i32>    list_val
  3: i32          computed_sum
}

/**
 * Stats response — computed statistics from the input list
 */
struct StatsResult {
  1: i32 list_size
  2: i32 list_sum
  3: i32 list_min
  4: i32 list_max
  5: i32 list_count
}

/**
 * EchoService: echoes back all data types
 */
service EchoService {
  EchoResult Echo(1: EchoArg arg)
}

/**
 * StatsService: computes statistics from input data
 */
service StatsService {
  StatsResult GetStats(1: StatsArg arg)
}
