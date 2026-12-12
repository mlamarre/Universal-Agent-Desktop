const { contextBridge, ipcRenderer } = require("electron");
contextBridge.exposeInMainWorld("desktop", {
  call: (method, params) => ipcRenderer.invoke("pi:call", method, params),
  listen: (callback) => {
    const handler = (_event, payload) => callback(payload);
    ipcRenderer.on("pi:event", handler);
    return () => ipcRenderer.removeListener("pi:event", handler);
  },
});
