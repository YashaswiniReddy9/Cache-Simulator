(function () {
  async function refresh() {
    try {
      const metrics = await CacheApp.api("/api/metrics");
      document.getElementById("totalRequests").textContent = metrics.totalRequests;
      document.getElementById("hitRatio").textContent = CacheApp.percent(metrics.overallHitRatio);
      document.getElementById("missRatio").textContent = CacheApp.percent(metrics.missRatio);
      document.getElementById("hitCount").textContent = `${metrics.totalHits} hits`;
      document.getElementById("missCount").textContent = `${metrics.cacheMisses} misses`;
      document.getElementById("l1Hits").textContent = metrics.l1Hits;
      document.getElementById("l2Hits").textContent = metrics.l2Hits;
      document.getElementById("evictions").textContent = metrics.totalEvictions;
      document.getElementById("avgCost").textContent = metrics.averageAccessCost.toFixed(2);
      await refreshHistory();
      await refreshCache();
      updateDashboardCharts(metrics);
    } catch (error) {
      console.error(error);
    }
  }

  async function refreshHistory() {
    const result = await CacheApp.api("/api/history");
    window.currentHistory = result.history;
    renderHistory(result.history);
  }

  function renderHistory(history) {
    const search = document.getElementById("historySearch").value.toLowerCase();
    const filter = document.getElementById("historyFilter").value;
    const body = document.getElementById("historyBody");
    body.innerHTML = "";
    history.filter(row => {
      const searchMatch = !search || `${row.id} ${row.cacheAction} ${row.operation}`.toLowerCase().includes(search);
      const filterMatch = filter === "all" || row.finalResult === filter;
      return searchMatch && filterMatch;
    }).slice(-300).reverse().forEach(row => {
      const tr = document.createElement("tr");
      tr.innerHTML = `<td>${row.requestNumber}</td><td>${row.id}</td><td>${row.operation}</td><td>${row.l1Result}</td><td>${row.l2Result}</td><td>${row.finalResult}</td><td>${row.cacheAction}</td><td>${row.accessCost}</td>`;
      body.appendChild(tr);
    });
  }

  async function refreshCache() {
    const result = await CacheApp.api("/api/cache");
    renderCache("l1", result.l1);
    renderCache("l2", result.l2);
  }

  function renderCache(prefix, cache) {
    document.getElementById(`${prefix}Size`).textContent = `${cache.size} / ${cache.capacity}`;
    const container = document.getElementById(`${prefix}Entries`);
    container.innerHTML = "";
    cache.entries.slice().reverse().forEach((entry, index) => {
      const div = document.createElement("div");
      div.className = "entry";
      if (index === 0) div.classList.add("hit");
      div.innerHTML = `<strong>#${entry.id}</strong><small>Freq: ${entry.frequency}</small><small>Priority: ${entry.priority}</small>`;
      container.appendChild(div);
    });
  }

  function updateDashboardCharts(metrics) {
    const ratioCanvas = document.getElementById("dashboardRatioChart");
    const levelCanvas = document.getElementById("dashboardLevelChart");
    if (CacheApp.charts.dashboardRatio) CacheApp.charts.dashboardRatio.destroy();
    if (CacheApp.charts.dashboardLevel) CacheApp.charts.dashboardLevel.destroy();
    CacheApp.charts.dashboardRatio = new Chart(ratioCanvas, {
      type:"doughnut",
      data:{labels:["Hits","Misses"],datasets:[{data:[metrics.totalHits,metrics.cacheMisses],backgroundColor:["#20b77a","#e8a23a"]}]},
      options:{responsive:true,maintainAspectRatio:true}
    });
    CacheApp.charts.dashboardLevel = new Chart(levelCanvas, {
      type:"bar",
      data:{labels:["L1","L2"],datasets:[{label:"Hits",data:[metrics.l1Hits,metrics.l2Hits],backgroundColor:["#3478f6","#8b5cf6"]}]},
      options:{responsive:true,scales:{y:{beginAtZero:true}}}
    });
  }

  window.dashboardRefresh = refresh;
  document.getElementById("historySearch").addEventListener("input", () => renderHistory(window.currentHistory || []));
  document.getElementById("historyFilter").addEventListener("change", () => renderHistory(window.currentHistory || []));
  refresh();
})();
