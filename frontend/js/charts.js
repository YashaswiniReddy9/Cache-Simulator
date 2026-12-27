(function () {
  async function runBenchmark() {
    const result = await CacheApp.api("/api/benchmark", {
      method:"POST",
      headers:{"Content-Type":"application/json"},
      body:JSON.stringify({
        l1Capacity:Number(document.getElementById("l1Capacity").value),
        l2Capacity:Number(document.getElementById("l2Capacity").value),
        l1Cost:Number(document.getElementById("l1Cost").value),
        l2Cost:Number(document.getElementById("l2Cost").value),
        memoryCost:Number(document.getElementById("memoryCost").value),
        mode:document.getElementById("cacheMode").value
      })
    });
    CacheApp.benchmarkData = result.benchmarks;
    renderBenchmark(result.benchmarks);
    renderCharts(result.benchmarks);
  }

  function renderBenchmark(rows) {
    const body = document.getElementById("benchmarkBody");
    body.innerHTML = "";
    rows.forEach(row => {
      const tr = document.createElement("tr");
      tr.innerHTML = `<td>${row.algorithm}</td><td>${row.totalHits}</td><td>${row.totalMisses}</td><td>${(row.hitRatio*100).toFixed(2)}%</td><td>${row.evictions}</td><td>${row.averageAccessCost.toFixed(2)}</td><td>${row.executionTimeMs.toFixed(3)} ms</td>`;
      body.appendChild(tr);
    });
  }

  function chart(name, canvasId, type, labels, datasets) {
    if (CacheApp.charts[name]) CacheApp.charts[name].destroy();
    CacheApp.charts[name] = new Chart(document.getElementById(canvasId), {
      type,
      data:{labels,datasets},
      options:{responsive:true,maintainAspectRatio:true,scales:type==="bar"?{y:{beginAtZero:true}}:{}}
    });
  }

  function renderCharts(rows) {
    const labels = rows.map(row => row.algorithm);
    chart("l1l2","l1l2Chart","bar",labels,[{label:"Hits",data:rows.map(row=>row.totalHits),backgroundColor:"#3478f6"}]);
    chart("ratio","ratioChart","doughnut",["Hits","Misses"],[{data:[rows[0].totalHits,rows[0].totalMisses],backgroundColor:["#20b77a","#e8a23a"]}]);
    chart("eviction","evictionChart","bar",labels,[{label:"Evictions",data:rows.map(row=>row.evictions),backgroundColor:"#8b5cf6"}]);
    chart("cost","costChart","bar",labels,[{label:"Average Access Cost",data:rows.map(row=>row.averageAccessCost),backgroundColor:"#2563eb"}]);
  }

  async function refreshAnalytics() {
    const metrics = await CacheApp.api("/api/metrics");
    chart("l1l2","l1l2Chart","bar",["L1","L2"],[
      {label:"Hits",data:[metrics.l1Hits,metrics.l2Hits],backgroundColor:["#3478f6","#8b5cf6"]}
    ]);
    chart("ratio","ratioChart","doughnut",["Hits","Misses"],[
      {data:[metrics.totalHits,metrics.cacheMisses],backgroundColor:["#20b77a","#e8a23a"]}
    ]);
  }

  document.getElementById("runBenchmark").addEventListener("click", runBenchmark);
  document.getElementById("downloadBenchmark").addEventListener("click", () => {
    if (!CacheApp.benchmarkData.length) {
      CacheApp.toast("Run the benchmark first");
      return;
    }
    const rows = CacheApp.benchmarkData.map(row => [row.algorithm,row.totalHits,row.totalMisses,row.hitRatio,row.evictions,row.averageAccessCost,row.executionTimeMs]);
    CacheApp.downloadCsv("cache_benchmark.csv",["Algorithm","Total Hits","Total Misses","Hit Ratio","Evictions","Average Access Cost","Execution Time ms"],rows);
  });
  refreshAnalytics();
})();
