# 操作系统实验3——多线程矩阵乘法

用于测试多线程矩阵乘法时间

## 构建

### windows

```cmd
mkdir build/windows
cd ./build/windows
cmake -G Ninja ../..
ninja
```

文件生成在 `./bin/windows/lab3.exe`

### linux

```bash
mkdir build && cd build
mkdir linux && cd linux
cmake ../..
make
```

文件生成在 `./bin/linux/lab3`

## 用法

```bash
./lab3 <rows_A> <cols_A> <rows_B> <cols_B> <num_threads>
```

可以使用文件夹下 `gendata.py` 自动生成测试数据，在目录 `./data/windows` 和 `./data/linux` 下。

