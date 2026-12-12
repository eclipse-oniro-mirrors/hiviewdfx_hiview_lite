#!/usr/bin/env python
# -*- coding: utf-8 -*-
# Copyright (c) 2026 Huawei Device Co., Ltd.
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
"""small设备hisysevent.def生成（对齐standard数据流）。

数据流（与standard build/ohos/packages侧hisysevent_process.py一致）：
  各部件bundle.json hisysevent_config标签
    -> hb preloader收集 -> parts_info/hisysevent_configs.json（yaml声明全集）
    -> ∩ 产品装配清单（vendor config.json）
    -> 装配且有标签的部件yaml列表（新增标签部件自动纳入）
    -> 复用build/ohos/hisysevent/gen_def_from_all_yaml.py合并校验
       生成hisysevent.zip
兜底：装配清单或标签缺失（如直接gn gen未跑build.sh）时，
      回退本仓hisysevent/目录yaml，保持既有裁剪行为。
"""
import argparse
import glob
import json
import os
import sys


def _load_assembled_parts(product_config_path):
    parts = set()
    conf = json.load(open(product_config_path))
    for subsystem in conf.get('subsystems', []):
        for comp in subsystem.get('components', []):
            if isinstance(comp, str):
                parts.add(comp)
            elif isinstance(comp, dict):
                name = comp.get('component', comp.get('name'))
                if name:
                    parts.add(name)
    return parts


def _collect_yaml_list(parts_config_path, assembled, source_root):
    """装配且有hisysevent_config标签的部件yaml（//路径转绝对路径）。"""
    declares = json.load(open(parts_config_path))
    yaml_list = []
    for part, configs in declares.items():
        if part not in assembled:
            continue
        for cfg in configs:
            if not cfg.startswith('//'):
                print("warning: part '{}' invalid config '{}', skipped".format(part, cfg))
                continue
            yaml_path = os.path.join(source_root, cfg[2:])
            if not os.path.isfile(yaml_path):
                print("warning: part '{}' yaml '{}' missing, skipped".format(part, cfg))
                continue
            yaml_list.append(yaml_path)
    return yaml_list


def main():
    parser = argparse.ArgumentParser(description='generate hisysevent.def from assembled parts')
    parser.add_argument('--parts-config', required=True,
                        help='parts_info/hisysevent_configs.json collected by hb loader')
    parser.add_argument('--product-config', required=True,
                        help='vendor product config.json (assembled parts)')
    parser.add_argument('--source-root', required=True, help='source tree root')
    parser.add_argument('--fallback-dir', required=True,
                        help='fallback yaml dir of this repo when assembly filter unavailable')
    parser.add_argument('--def-path', required=True, help='output dir for hisysevent.zip')
    args = parser.parse_args()

    sys.path.insert(0, os.path.join(args.source_root, 'build', 'ohos', 'hisysevent'))
    from gen_def_from_all_yaml import merge_hisysevent_config  # noqa: E402

    try:
        assembled = _load_assembled_parts(args.product_config)
        yaml_list = _collect_yaml_list(args.parts_config, assembled, args.source_root)
    except Exception as err:  # noqa: BLE001
        print('warning: assembly filter unavailable({}), fallback to repo yaml'.format(err))
        yaml_list = []
    if not yaml_list:
        yaml_list = sorted(glob.glob(os.path.join(args.fallback_dir, '*.yaml')))
        print('info: use fallback yaml list, count={}'.format(len(yaml_list)))

    print('merged yaml count={} (assembled parts with tag)'.format(len(yaml_list)))
    merge_hisysevent_config(yaml_list, args.def_path)
    return 0


if __name__ == '__main__':
    sys.exit(main())
