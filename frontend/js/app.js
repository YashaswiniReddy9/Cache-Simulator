window.CacheApp = {
  currentTrace: [],
  benchmarkData: [],
  charts: {},

  async api(path, options = {}) {
    const response = await fetch(path, options);
    if (!response.ok) throw new Error(`HTTP ${response.status}`);
    return response.json();
  },

  toast(message) {
    const toast = document.getElementById("toast");
    toast.textContent = message;
    toast.classList.add("show");
    setTimeout(() => toast.classList.remove("show"), 2400);
  },

  percent(value) {
    return `${(value * 100).toFixed(1)}%`;
  },

  downloadCsv(filename, headers, rows) {
    const csv = [headers.join(","), ...rows.map(row => row.join(","))].join("\n");
    const url = URL.createObjectURL(new Blob([csv], { type: "text/csv" }));
    const link = document.createElement("a");
    link.href = url;
    link.download = filename;
    link.click();
    URL.revokeObjectURL(url);
  }
};

document.querySelectorAll(".nav-link").forEach(button => {
  button.addEventListener("click", () => {
    document.querySelectorAll(".nav-link").forEach(item => item.classList.remove("active"));
    document.querySelectorAll(".page").forEach(page => page.classList.remove("active"));
    button.classList.add("active");
    document.getElementById(button.dataset.section).classList.add("active");
    document.getElementById("pageTitle").textContent = button.textContent;
  });
});

CacheApp.api("/api/health").then(result => {
  document.getElementById("backendStatus").textContent = result.status === "ok" ? "C++17 API" : "Offline";
}).catch(() => CacheApp.toast("Backend is not reachable"));
