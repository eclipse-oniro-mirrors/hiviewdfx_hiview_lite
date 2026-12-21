#!/usr/bin/env python
# -*- coding: utf-8 -*-
# Copyright (c) 2022 Huawei Device Co., Ltd.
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
import json
import math
import os
import stat
import sys
import tarfile

BLOCK_SIZE = 512
FILE_NAME_SIZE = 100
FILE_SIZE_POS = 124
FILE_SIZE_SIZE = 12
TYPE_FLAG_POS = 156
TYPE_FLAG_SIZE = 1
# delete two-layer directory as the name
BASE_INDEX = 2


class IndexInfo:
    def __init__(self, name, block_pos, block_count):
        pos = 0
        for _ in range(0, BASE_INDEX):
            pos = name.find('/', pos)
            pos += 1
        suffix = name.rfind('.')
        self.name_ = name[pos:suffix]
        self.block_pos_ = block_pos
        self.block_count_ = block_count


class TarIndexGenerator:
    def __init__(self):
        self.tar_file_path_ = ""
        self.tar_json_path_ = ""


    def create_index_file(self, file):
        items = []
        total_size = file.seek(0, os.SEEK_END)
        file.seek(0, os.SEEK_SET)
        try:
            while file.tell() < total_size:
                pos = file.tell() // BLOCK_SIZE
                name = file.read(FILE_NAME_SIZE).decode().strip('\00')
                file.seek(FILE_SIZE_POS - FILE_NAME_SIZE, os.SEEK_CUR)
                s_size = file.read(FILE_SIZE_SIZE).decode().strip('\00')
                if len(s_size) == 0:
                    file.seek(BLOCK_SIZE - FILE_SIZE_POS - FILE_SIZE_SIZE, os.SEEK_CUR)
                    continue

                n_size = int(s_size, 8)
                if n_size == 0:
                    file.seek(BLOCK_SIZE - FILE_SIZE_POS - FILE_SIZE_SIZE, os.SEEK_CUR)
                    continue
                elif n_size < 0:
                    print("posix_header.size error: ", n_size)
                    break

                file.seek(TYPE_FLAG_POS - FILE_SIZE_POS - FILE_SIZE_SIZE, os.SEEK_CUR)
                type_flag = file.read(TYPE_FLAG_SIZE).decode().strip('\00')
                if type_flag != 0 and type_flag != '0':
                    file.seek(BLOCK_SIZE - TYPE_FLAG_POS - TYPE_FLAG_SIZE, os.SEEK_CUR)
                    continue

                n_body = math.ceil(n_size / BLOCK_SIZE)
                file.seek(BLOCK_SIZE - TYPE_FLAG_POS - TYPE_FLAG_SIZE, os.SEEK_CUR)
                s_body = file.read(n_body * BLOCK_SIZE).decode().strip('\00')
                item = IndexInfo(name, pos + 1, n_body)  # pos is the index of header
                items.append(item)
        except ZeroDivisionError:
            print("zero devision (just for codecheck)")
            return
        except ValueError:
            print("value error!")
            return

        self.generate_index_file(items)


    def make_tarfile(self, source_dir, out_dir=''):
        if len(source_dir) == 0:
            print("invalid params")
            return

        tar_name = ''
        if source_dir[-1] == '/':
            base_name = source_dir[:-1]
            pos = source_dir.rfind('/', 0, len(source_dir) - 1)
            if pos < 0:
                tar_name = source_dir[:-1]
            else:
                tar_name = source_dir[pos + 1:-1]
        else:
            base_name = source_dir
            pos = source_dir.rfind('/', 0, len(source_dir))
            if pos < 0:
                tar_name = source_dir
            else:
                tar_name = source_dir[pos + 1:]

        if out_dir:
            prefix = out_dir.rstrip('/') + '/' + base_name.rsplit('/', 1)[-1]
        else:
            prefix = base_name
        self.tar_file_path_ = prefix + '.tar'
        self.tar_json_path_ = prefix + '.json'

        with tarfile.open(self.tar_file_path_, 'w', format=tarfile.GNU_FORMAT) as tar:
            tar.add(source_dir, arcname=os.path.basename(source_dir + '/' + tar_name))


    def parse_tarfile(self, source_dir, out_dir=''):
        self.make_tarfile(source_dir, out_dir)
        try:
            with open(self.tar_file_path_, 'rb') as file:
                self.create_index_file(file)
        except FileNotFoundError:
            print("error! tar file is not exist")


    def generate_index_file(self, items):
        if len(items) == 0:
            print("list of collect files is empty")
            return

        json_dict = {}
        for item in items:
            pos_list = []
            pos_list.append(item.block_pos_)
            pos_list.append(item.block_count_)
            json_dict[item.name_] = pos_list

        json_str = json.dumps(json_dict, separators=(',', ':'))

        flags = os.O_RDWR | os.O_CREAT
        mode = stat.S_IRUSR | stat.S_IWUSR
        try:
            with os.fdopen(os.open(self.tar_json_path_, flags, mode), 'w') as file:
                file.write(json_str)
        except FileNotFoundError:
            print("error! can not open file")


def main():
    argc = len(sys.argv)
    if argc <= 1:
        print("too few argument")
        return

    tar_obj = TarIndexGenerator()
    if argc == 3:
        tar_obj.parse_tarfile(sys.argv[1], sys.argv[2])
    else:
        for i in range(1, argc):
            tar_obj.parse_tarfile(sys.argv[i])


if __name__ == "__main__":
    sys.exit(main())
