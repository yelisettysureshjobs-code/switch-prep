import { useEffect, useRef, useState } from "react";

const InfiniteScrollWithObserver = () => {
  const [data, setData] = useState([...new Array(30)]);
  const [loading, setLoading] = useState(false);
  const ref = useRef(null);
  const addMore = () => {
    setLoading(true);
    setTimeout(() => {
      setLoading(false);
      setData((prev) => [...prev, ...new Array(10)]);
    }, 2000);
  };
  useEffect(() => {
    const observer = new IntersectionObserver(
      function (elements) {
        if (elements[0].isIntersecting) {
          addMore();
          observer.unobserve(elements[0].target);
        }
      },
      {
        threshold: 0.6,
      },
    );

    observer.observe(ref.current);
    return () => {
      observer.disconnect();
    };
  }, [data.length]);

  return (
    <div className="flex items-center justify-center w-screen  h-screen">
      <div className=" rounded-md h-96 overflow-y-scroll w-80 border border-solid border-black flex flex-col p-2 gap-y-2">
        {data.map((val, index) => {
          return (
            <div
              ref={index === data.length - 1 ? ref : null}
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

export default InfiniteScrollWithObserver;
