import { useState } from "react";

const Threshold = 40;

const InfiniteScrollWithHeight = () => {
  const [data, setData] = useState([...new Array(30)]);
  const [loading, setLoading] = useState(false);

  const handleScroll = (event) => {
    const scrollHeight = event.target.scrollHeight;
    const clientHeight = event.target.clientHeight;
    const scrollTop = event.target.scrollTop;
    const remainingScroll = scrollHeight - (clientHeight + scrollTop);
    if (remainingScroll < Threshold && !loading) {
      addMore();
    }
  };

  const addMore = () => {
    setLoading(true);
    setTimeout(() => {
      setLoading(false);
      setData((prev) => [...prev, ...new Array(10)]);
    }, 2000);
  };

  return (
    <div className="flex items-center justify-center w-screen  h-screen">
      <div
        onScroll={handleScroll}
        className=" rounded-md h-96 overflow-y-scroll w-80 border border-solid border-black flex flex-col p-2 gap-y-2"
      >
        {data.map((val, index) => {
          return (
            <div
              key={index}
              className="rounded-md p-2 border border-solid border-black "
            >
              {index + 1}
            </div>
          );
        })}
        {loading && <div className="px-2">loading...</div>}
      </div>
    </div>
  );
};

export default InfiniteScrollWithHeight;
