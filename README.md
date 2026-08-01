# plan8s (0.0.1)

Basit ve okunabilir bir programlama dili denemesi. Kaynak kodu (`.p8`) okuyup C koduna derler ve çalıştırır.

## Derleme

```sh
make
```

## Kullanım

```sh
./plan8s examples/hello.p8
```

## Dil Örneği

```text
fn main:
    x := 10
    name := "hello"
    pi := 3.14

    if x > 5:
        print "buyuk"
    else:
        print "kucuk"

    for i in 0..10:
        print i
```

## Yapı

- `src/lexer.c` — lexer (token üretimi)
- `src/parser.c` — parser (AST oluşturma)
- `src/ast.c` — AST düğümleri
- `src/codegen.c` — C kod üretimi
- `examples/` — örnek programlar

## Temizleme

```sh
make clean
```
