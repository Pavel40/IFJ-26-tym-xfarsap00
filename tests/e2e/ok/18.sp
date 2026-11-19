import ifj26.*

@main def main(): Unit =
  val a = 3
  val b = 5
  var out = 0
  if a < b then
    out = out + 1
  else
    ()
  if a <= b then
    out = out + 10
  else
    ()
  if a > b then
    out = out + 100
  else
    ()
  if a >= b then
    out = out + 1000
  else
    ()
  if a == b then
    out = out + 10000
  else
    ()
  if a != b then
    out = out + 100000
  else
    ()
  print(out)
