"""Emula un ELM327 y expone un WebSocket para clientes en el navegador."""

import argparse
import asyncio
import subprocess
import sys

import websockets


async def atender_navegador(websocket, host_elm: str, puerto_elm: int) -> None:
    """Reenvía mensajes entre el WebSocket del navegador y el ELM por TCP."""
    try:
        lector, escritor = await asyncio.open_connection(host_elm, puerto_elm)
    except OSError as error:
        await websocket.close(code=1011, reason=f"No conecta con el emulador ELM: {error}")
        return

    async def tcp_a_websocket() -> None:
        while datos := await lector.read(4096):
            await websocket.send(datos.decode("ascii", errors="replace"))

    tarea_lectura = asyncio.create_task(tcp_a_websocket())
    try:
        async for mensaje in websocket:
            datos = mensaje.encode("ascii") if isinstance(mensaje, str) else mensaje
            escritor.write(datos)
            await escritor.drain()
    finally:
        tarea_lectura.cancel()
        escritor.close()
        await escritor.wait_closed()


async def ejecutar(args: argparse.Namespace) -> int:
    comando_elm = [
        sys.executable,
        "-m",
        "elm",
        "-n",
        str(args.puerto_elm),
        "-i",
        args.host_elm,
        "-s",
        args.escenario,
    ]
    proceso_elm = subprocess.Popen(comando_elm)
    print(
        f"ELM emulado en TCP {args.host_elm}:{args.puerto_elm}; "
        f"WebSocket para index.html en ws://127.0.0.1:{args.puerto_ws}",
        flush=True,
    )

    try:
        async with websockets.serve(
            lambda ws: atender_navegador(ws, args.host_elm, args.puerto_elm),
            "127.0.0.1",
            args.puerto_ws,
        ):
            await asyncio.to_thread(proceso_elm.wait)
    finally:
        if proceso_elm.poll() is None:
            proceso_elm.terminate()
            await asyncio.to_thread(proceso_elm.wait)
    return proceso_elm.returncode or 0


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Emula un ELM327 y conecta index.html directamente por WebSocket."
    )
    parser.add_argument("--host-elm", default="127.0.0.1", help="Interfaz TCP del ELM.")
    parser.add_argument("--puerto-elm", type=int, default=35000, help="Puerto TCP del ELM.")
    parser.add_argument("--puerto-ws", type=int, default=8765, help="Puerto WebSocket para el navegador.")
    parser.add_argument("--escenario", default="car", help="Escenario del vehículo.")
    args = parser.parse_args()

    try:
        return asyncio.run(ejecutar(args))
    except KeyboardInterrupt:
        return 0


if __name__ == "__main__":
    raise SystemExit(main())
